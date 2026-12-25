#include "PlaybackView.h"
#include <QUuid>

namespace {
constexpr int Day = 24 * 3600;
int secondOf(const QDateTime &t, const QDate &day)
{
    return t.date() > day ? Day : t.date() < day ? 0 : QTime(0, 0).secsTo(t.time());
}
}

PlaybackView::PlaybackView(ApiClient *api, const Directory *directory, QObject *parent)
    : QObject(parent), m_api(api), m_directory(directory), m_tile(new Tile(makeSession(api, false, this), this)),
      m_player(QUuid::createUuid().toString(QUuid::WithoutBraces)), m_date(QDate::currentDate())
{
    m_tick.setInterval(500);
    connect(&m_tick, &QTimer::timeout, this, &PlaybackView::secondChanged);
    // 连续拖动时只播放最后停下的位置，录像机能同时回放的路数很少
    m_seek.setSingleShot(true);
    m_seek.setInterval(300);
    connect(&m_seek, &QTimer::timeout, this, &PlaybackView::play);
    connect(m_tile, &Tile::changed, this, [this] {
        // 时间从真正出图时开始走
        if (m_tile->playing() && !m_clock.isValid() && !m_paused) {
            m_clock.start();
            m_tick.start();
        } else if (!m_tile->playing() && m_clock.isValid()) {
            hold();
        }
    });
}

QVariantList PlaybackView::segments() const
{
    QVariantList list;
    for (const auto &i : m_items)
        list.append(QVariantMap{{"start", secondOf(i.start, m_date)}, {"end", secondOf(i.end, m_date)}});
    return list;
}

int PlaybackView::second() const
{
    return qMin(Day - 1, m_second + (m_clock.isValid() ? int(m_clock.elapsed() * m_speed / 1000) : 0));
}

void PlaybackView::hold()
{
    m_second = second();
    m_clock.invalidate();
    m_tick.stop();
    emit secondChanged();
}

void PlaybackView::open(double channel)
{
    if (qint64(channel) == m_channel)
        return;
    stop();
    m_channel = qint64(channel);
    m_tile->setChannel(m_channel, m_directory->channels.value(m_channel).name);
    query();
}

void PlaybackView::setDate(const QString &date)
{
    const QDate d = QDate::fromString(date, "yyyy-MM-dd");
    if (!d.isValid() || d == m_date)
        return;
    stop();
    m_date = d;
    query();
}

void PlaybackView::query()
{
    m_items.clear();
    m_note.clear();
    m_second = 0;
    emit secondChanged();
    if (!m_channel) {
        emit changed();
        return;
    }
    m_loading = true;
    emit changed();
    const quint64 id = ++m_query;
    m_api->records(m_channel, m_date, [this, id](const QVector<RecordItem> &items, bool complete, const QString &error) {
        if (id != m_query)
            return;
        m_loading = false;
        m_items = items;
        if (!error.isEmpty())
            m_note = error;
        else if (items.isEmpty())
            m_note = QStringLiteral("这一天没有录像，请换个日期");
        else if (!complete)
            m_note = QStringLiteral("设备没有返回全部录像，时间轴可能不完整");
        if (!items.isEmpty()) {
            m_second = secondOf(items.first().start, m_date);
            emit secondChanged();
        }
        emit changed();
    });
}

void PlaybackView::seek(int second)
{
    if (!m_channel)
        return;
    m_clock.invalidate();
    m_tick.stop();
    m_second = qBound(0, second, Day - 1);
    m_running = true;
    m_paused = false;
    m_speed = 1; // 新的回放总是从原速开始
    m_seek.start();
    emit secondChanged();
    emit changed();
}

void PlaybackView::nextSegment()
{
    for (const auto &i : m_items)
        if (secondOf(i.start, m_date) > second()) {
            seek(secondOf(i.start, m_date));
            return;
        }
}

void PlaybackView::play()
{
    m_note.clear();
    const QDateTime at(m_date, QTime(0, 0).addSecs(m_second));
    for (const auto &i : m_items)
        if (at >= i.start && at < i.end) {
            const QDateTime end = i.end;
            m_tile->session()->start([this, end](const Session::Reply &reply) {
                // 中断后从已播放到的位置继续
                m_api->playback(m_channel, QDateTime(m_date, QTime(0, 0).addSecs(second())), end, m_player, reply);
            });
            emit changed();
            return;
        }
    m_running = false;
    m_tile->session()->stop();
    m_api->stopPlayer(m_player);
    m_note = QStringLiteral("%1 没有录像").arg(at.time().toString("HH:mm:ss"));
    emit changed();
}

void PlaybackView::toggle()
{
    if (!m_running) {
        seek(second());
        return;
    }
    const bool pause = !m_paused;
    const QString stream = m_tile->session()->info().stream;
    if (stream.isEmpty())
        return;
    if (pause)
        m_tile->session()->setPaused(true); // 先停掉无数据检查
    m_api->playbackControl(stream, pause ? "PAUSE" : "RESUME", 0, [this, pause](const QString &e) {
        if (!e.isEmpty()) {
            m_tile->session()->setPaused(m_paused);
            emit failed(e);
            return;
        }
        m_paused = pause;
        m_tile->session()->setPaused(pause);
        if (pause) {
            hold();
        } else {
            m_clock.start();
            m_tick.start();
        }
        emit changed();
    });
}

void PlaybackView::setSpeed(double speed)
{
    const QString stream = m_tile->session()->info().stream;
    if (!m_running || stream.isEmpty() || qFuzzyCompare(speed, m_speed))
        return;
    m_api->playbackControl(stream, "SPEED", speed, [this, speed](const QString &e) {
        if (!e.isEmpty()) {
            emit failed(e);
            return;
        }
        const bool ticking = m_clock.isValid();
        hold(); // 之前的部分按旧倍速结算
        m_speed = speed;
        if (ticking) {
            m_clock.start();
            m_tick.start();
        }
        emit changed();
    });
}

void PlaybackView::finished(const QString &stream)
{
    if (!m_running || stream != m_tile->session()->info().stream)
        return;
    hold();
    m_running = false;
    m_tile->session()->finish(QStringLiteral("这段录像已播放完毕"));
    emit changed();
}

void PlaybackView::stop()
{
    m_seek.stop();
    m_clock.invalidate();
    m_tick.stop();
    if (m_running) {
        m_running = false;
        m_api->stopPlayer(m_player);
    }
    m_paused = false;
    m_speed = 1;
    m_tile->session()->stop();
    emit changed();
}

void PlaybackView::setActive(bool on)
{
    if (!on && m_active) {
        hold();
        stop();
    }
    m_active = on;
}
