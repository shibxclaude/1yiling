#include "HttpFlvSource.h"
#include <QElapsedTimer>
#include <QNetworkProxy>
#include <QSslSocket>

namespace {
constexpr int Slice = 100;
constexpr int ConnectTimeout = 8000;
constexpr int MaxHeader = 16 * 1024;
}

HttpFlvSource::HttpFlvSource(const std::atomic<bool> &stopped, const std::atomic<bool> &paused) : m_stopped(stopped), m_paused(paused) {}

HttpFlvSource::~HttpFlvSource()
{
    if (m_socket)
        m_socket->abort();
}

bool HttpFlvSource::waitFor(bool (*done)(QSslSocket *), int timeoutMs)
{
    QElapsedTimer t;
    t.start();
    while (!done(m_socket.get())) {
        if (m_stopped || t.elapsed() > timeoutMs || m_socket->state() == QAbstractSocket::UnconnectedState)
            return false;
        // 连接和握手阶段都由读事件推进
        if (m_socket->state() == QAbstractSocket::ConnectedState)
            m_socket->waitForReadyRead(Slice);
        else
            m_socket->waitForConnected(Slice);
    }
    return true;
}

bool HttpFlvSource::open(const QUrl &url, const Trust &trust, QString *error)
{
    const bool tls = url.scheme() == QLatin1String("https");
    m_socket.reset(new QSslSocket);
    m_socket->setProxy(QNetworkProxy::NoProxy);
    QList<QSslError> sslErrors;
    if (tls) {
        // 不让 Qt 直接中断，握手后按自己的规则检查，通过之前不发送任何内容
        m_socket->setPeerVerifyMode(QSslSocket::QueryPeer);
        QObject::connect(m_socket.get(), QOverload<const QList<QSslError> &>::of(&QSslSocket::sslErrors), m_socket.get(),
                         [&](const QList<QSslError> &e) { sslErrors += e; });
        m_socket->connectToHostEncrypted(url.host(), quint16(url.port(443)));
    } else {
        m_socket->connectToHost(url.host(), quint16(url.port(80)));
    }
    const bool up = waitFor(tls ? [](QSslSocket *s) { return s->isEncrypted(); }
                                : [](QSslSocket *s) { return s->state() == QAbstractSocket::ConnectedState; },
                            ConnectTimeout);
    if (!up) {
        *error = QStringLiteral("连接不上视频服务器");
        return false;
    }
    m_socket->disconnect();
    if (tls && !trust.accepts(m_socket->peerCertificate(), sslErrors)) {
        *error = QStringLiteral("服务器证书与已信任的不一致，请重新登录确认");
        return false;
    }
    m_socket->setSocketOption(QAbstractSocket::LowDelayOption, 1);
    m_socket->setSocketOption(QAbstractSocket::KeepAliveOption, 1);
    const QByteArray path = url.toEncoded(QUrl::RemoveScheme | QUrl::RemoveAuthority | QUrl::RemoveFragment);
    m_socket->write("GET " + path + " HTTP/1.1\r\nHost: " + url.host().toLatin1() + "\r\nUser-Agent: gbplayer\r\nAccept: */*\r\nConnection: close\r\n\r\n");

    QByteArray line;
    if (!readLine(&line)) {
        *error = QStringLiteral("视频服务器没有响应");
        return false;
    }
    const int status = line.split(' ').value(1).toInt();
    for (int size = 0;;) {
        if (!readLine(&line) || (size += line.size()) > MaxHeader) {
            *error = QStringLiteral("视频服务器没有响应");
            return false;
        }
        if (line.isEmpty())
            break;
        const QByteArray lower = line.toLower();
        if (lower.startsWith("transfer-encoding:") && lower.contains("chunked"))
            m_chunked = true;
    }
    if (status != 200) {
        *error = status == 401 || status == 403 ? QStringLiteral("播放授权已过期") : QStringLiteral("视频已不存在（%1）").arg(status);
        return false;
    }
    return true;
}

bool HttpFlvSource::readLine(QByteArray *line)
{
    line->clear();
    char c;
    while (line->size() < MaxHeader) {
        if (fill(&c, 1) != 1)
            return false;
        if (c == '\n') {
            if (line->endsWith('\r'))
                line->chop(1);
            return true;
        }
        line->append(c);
    }
    return false;
}

/// 读原始字节，直到有数据、断开、停止或超时。
int HttpFlvSource::fill(char *buf, int size)
{
    QElapsedTimer t;
    t.start();
    while (m_socket->bytesAvailable() == 0) {
        if (m_stopped)
            return 0;
        if (m_socket->state() != QAbstractSocket::ConnectedState) {
            m_error = QStringLiteral("视频中断");
            return 0;
        }
        if (m_paused)
            t.restart(); // 暂停回放时本来就没有数据
        if (t.elapsed() > idleTimeoutMs) {
            m_error = QStringLiteral("视频没有数据");
            return 0;
        }
        m_socket->waitForReadyRead(Slice);
    }
    return int(m_socket->read(buf, size));
}

int HttpFlvSource::read(char *buf, int size)
{
    if (!m_error.isEmpty())
        return 0; // FFmpeg 读到结尾后还会再试几次，不能每次都重新等待
    if (m_chunked && m_chunkLeft == 0) {
        QByteArray line;
        if (!m_firstChunk && !readLine(&line)) // 上一块末尾的换行
            return 0;
        m_firstChunk = false;
        bool ok = false;
        if (!readLine(&line))
            return 0;
        m_chunkLeft = line.split(';').first().trimmed().toLongLong(&ok, 16);
        if (!ok || m_chunkLeft <= 0) {
            m_error = QStringLiteral("视频结束");
            m_chunkLeft = 0;
            return 0;
        }
    }
    const int n = fill(buf, m_chunked ? int(qMin<qint64>(size, m_chunkLeft)) : size);
    if (n > 0) {
        m_total += n;
        if (m_chunked)
            m_chunkLeft -= n;
    }
    return qMax(n, 0);
}
