#pragma once
#include "core/Trust.h"
#include <QObject>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>

/// 平台状态推送 /ws/events，断开后自动重连。
class EventSocket : public QObject {
    Q_OBJECT
public:
    explicit EventSocket(QObject *parent = nullptr);
    ~EventSocket() override;
    void open(const QUrl &server, const Trust &trust, const QString &token);
    void close();
    bool live() const { return m_live; }

signals:
    void liveChanged(bool live);
    void devicesChanged();
    void playbackFinished(const QString &stream);
    void unauthorized();

private:
    void connectNow();
    void setLive(bool on);

    QWebSocket m_socket;
    QUrl m_url;
    Trust m_trust;
    QString m_token;
    QTimer m_retry;
    int m_failures = 0;
    bool m_live = false;
};
