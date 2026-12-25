#pragma once
#include "player/Session.h"
#include <QObject>

/// 一个画面窗口：放了哪个通道、显示什么文字。视频资源在 Session 里，两个窗口可以对调 Session。
class Tile : public QObject {
    Q_OBJECT
    Q_PROPERTY(double channelId READ channelId NOTIFY changed)
    Q_PROPERTY(QString name READ name NOTIFY changed)
    Q_PROPERTY(bool playing READ playing NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool canRetry READ canRetry NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(QString hint READ hint NOTIFY changed)
    Q_PROPERTY(QString brief READ brief NOTIFY statsChanged)
    Q_PROPERTY(QString detail READ detail NOTIFY statsChanged)
public:
    Tile(Session *session, QObject *parent);

    qint64 channelId() const { return m_channel; }
    QString name() const { return m_name; }
    void setChannel(qint64 id, const QString &name);
    Session *session() const { return m_session; }
    static void swap(Tile *a, Tile *b);

    bool playing() const { return m_session->state() == Session::Playing; }
    bool busy() const { return m_session->state() == Session::Requesting || m_session->state() == Session::Connecting; }
    bool canRetry() const { return m_session->state() == Session::Waiting; }
    QString message() const;
    QString hint() const;
    QString brief() const;
    QString detail() const;
    Q_INVOKABLE void retry() { m_session->retryNow(); }

    QString running; ///< 会话正在播放的内容，由 Wall 用来判断是否需要重新点播

signals:
    void changed();
    void statsChanged();
    void sessionChanged();

private:
    void attach(Session *s);

    qint64 m_channel = 0;
    QString m_name;
    Session *m_session = nullptr;
};
