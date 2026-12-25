#include "Session.h"
#include "StreamWorker.h"

int retryDelayMs(int failures, bool everPlayed)
{
    if (everPlayed)
        return failures <= 5 ? 1000 << (qMax(failures, 1) - 1) : 60000;
    return failures <= 1 ? 12000 : 60000;
}

Session::Session(MakeWorker makeWorker, QObject *parent) : QObject(parent), m_make(std::move(makeWorker)), m_frames(std::make_shared<FrameBox>())
{
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &Session::request);
    // 稳定播放一段时间才清零，避免反复断流时一直每秒重试
    m_stable.setSingleShot(true);
    m_stable.setInterval(30000);
    connect(&m_stable, &QTimer::timeout, this, [this] { m_failures = 0; });
}

Session::~Session() { dropWorker(); }

void Session::set(State s, const QString &message)
{
    m_state = s;
    m_message = message;
    emit changed();
}

void Session::dropWorker()
{
    if (!m_worker)
        return;
    StreamWorker *w = m_worker;
    m_worker = nullptr;
    w->disconnect(this);
    w->stop();
    // 不等待线程，结束后自行删除
    connect(w, &QThread::finished, w, &QObject::deleteLater);
    if (!w->isRunning()) // 还没启动，或刚好在连接信号之前结束
        w->deleteLater();
}

void Session::start(Request request, bool online)
{
    dropWorker();
    m_retry.stop();
    m_stable.stop();
    m_request = std::move(request);
    m_failures = 0;
    m_everPlayed = false;
    m_online = online;
    m_paused = false;
    m_stats = {};
    this->request();
}

void Session::stop()
{
    ++m_generation;
    dropWorker();
    m_retry.stop();
    m_stable.stop();
    m_request = nullptr;
    m_info = {};
    m_stats = {};
    m_frames->clear();
    set(Idle);
}

void Session::finish(const QString &message)
{
    ++m_generation;
    dropWorker();
    m_retry.stop();
    m_request = nullptr;
    set(Idle, message);
}

void Session::retryNow()
{
    if (m_request && (m_state == Waiting || m_state == Offline))
        request();
}

void Session::setOnline(bool online)
{
    const bool back = online && !m_online;
    m_online = online;
    if (!m_request)
        return;
    if (!online) {
        ++m_generation;
        dropWorker();
        m_retry.stop();
        m_stable.stop();
        m_frames->clear();
        set(Offline, QStringLiteral("设备离线"));
    } else if (back) {
        m_failures = 0;
        request();
    }
}

void Session::setPaused(bool on)
{
    m_paused = on;
    if (m_worker)
        m_worker->setPaused(on);
}

void Session::setAudio(bool on)
{
    m_audio = on;
    if (m_worker)
        m_worker->setAudio(on);
}

void Session::request()
{
    if (!m_request)
        return;
    const quint64 gen = ++m_generation;
    if (!m_online) {
        m_frames->clear();
        set(Offline, QStringLiteral("设备离线"));
        return;
    }
    set(Requesting);
    QPointer<Session> self(this);
    m_request([self, gen](const PlayInfo &info, const QString &error) {
        if (!self || self->m_generation != gen)
            return;
        if (error.isEmpty())
            self->connectTo(info);
        else
            self->fail(error);
    });
}

void Session::connectTo(const PlayInfo &info)
{
    m_info = info;
    m_worker = m_make(info, m_frames);
    connect(m_worker, &StreamWorker::playing, this, [this] {
        m_everPlayed = true;
        m_stable.start();
        set(Playing);
    });
    connect(m_worker, &StreamWorker::failed, this, &Session::fail);
    connect(m_worker, &StreamWorker::stats, this, [this](const StreamStats &s) {
        m_stats = s;
        emit statsChanged();
    });
    connect(m_worker, &StreamWorker::audio, this, &Session::audio);
    m_worker->setAudio(m_audio);
    m_worker->setPaused(m_paused);
    set(Connecting);
    m_worker->start();
}

void Session::fail(const QString &reason)
{
    dropWorker();
    m_stable.stop();
    m_frames->clear();
    ++m_failures;
    m_retry.start(retryDelayMs(m_failures, m_everPlayed));
    set(Waiting, reason);
}
