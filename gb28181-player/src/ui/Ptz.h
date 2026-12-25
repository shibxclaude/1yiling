#pragma once
#include <QObject>
#include <QTimer>

class ApiClient;

/// 云台：按住时每秒重发一次，松开、换通道、失去焦点、退出时发停止。平台 3 秒收不到续发也会自己停。
class Ptz : public QObject {
    Q_OBJECT
    Q_PROPERTY(int speed MEMBER m_speed NOTIFY changed)
    Q_PROPERTY(QString active READ active NOTIFY changed)
public:
    Ptz(ApiClient *api, QObject *parent);
    QString active() const { return m_command; }
    Q_INVOKABLE void press(double channel, const QString &command);
    Q_INVOKABLE void release();

signals:
    void changed();
    void failed(const QString &reason);

private:
    void send();

    ApiClient *m_api;
    QTimer m_repeat;
    qint64 m_channel = 0;
    QString m_command;
    int m_speed = 4;
};
