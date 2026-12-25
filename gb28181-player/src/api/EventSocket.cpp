#include "EventSocket.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkProxy>

EventSocket::EventSocket(QObject *parent) : QObject(parent)
{
    m_socket.setProxy(QNetworkProxy::NoProxy);
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &EventSocket::connectNow);
    connect(&m_socket, &QWebSocket::sslErrors, this, [this](const QList<QSslError> &e) {
        const auto cert = e.isEmpty() ? QSslCertificate() : e.first().certificate();
        if (m_trust.accepts(cert, e))
            m_socket.ignoreSslErrors(e);
    });
    connect(&m_socket, &QWebSocket::connected, this, [this] {
        // 保存过指纹时，能通过系统校验的其他证书也不接受；令牌要在检查之后才发送
        const auto cert = m_socket.sslConfiguration().peerCertificate();
        if (!m_trust.pin.isEmpty() && !cert.isNull() && Trust::fingerprint(cert) != m_trust.pin) {
            m_socket.abort();
            return;
        }
        m_socket.sendTextMessage(m_token);
    });
    connect(&m_socket, &QWebSocket::textMessageReceived, this, [this](const QString &text) {
        const auto o = QJsonDocument::fromJson(text.toUtf8()).object();
        const QString type = o.value("type").toString();
        if (type == QLatin1String("ready")) {
            m_failures = 0;
            setLive(true);
            emit devicesChanged(); // 断开期间可能漏掉变化
        } else if (type == QLatin1String("playback-finished")) {
            emit playbackFinished(o.value("data").toObject().value("stream").toString());
        } else if (type == QLatin1String("device") || type == QLatin1String("catalog")) {
            emit devicesChanged();
        }
    });
    connect(&m_socket, &QWebSocket::disconnected, this, [this] {
        setLive(false);
        if (m_token.isEmpty())
            return;
        if (int(m_socket.closeCode()) == 4401)
            emit unauthorized();
        m_retry.start(qMin(30000, 1000 << qMin(m_failures++, 5)));
    });
}

EventSocket::~EventSocket()
{
    // Qt 5.12 的 QWebSocket 在析构时还会发出 disconnected，那时其他成员已经销毁
    m_socket.disconnect(this);
    m_socket.abort();
}

void EventSocket::open(const QUrl &server, const Trust &trust, const QString &token)
{
    close();
    m_url = server;
    m_url.setScheme("wss");
    m_url.setPath("/ws/events");
    m_trust = trust;
    m_token = token;
    connectNow();
}

void EventSocket::close()
{
    m_token.clear();
    m_failures = 0;
    m_retry.stop();
    m_socket.abort();
    setLive(false);
}

void EventSocket::connectNow()
{
    if (!m_token.isEmpty())
        m_socket.open(m_url);
}

void EventSocket::setLive(bool on)
{
    if (on == m_live)
        return;
    m_live = on;
    emit liveChanged(on);
}
