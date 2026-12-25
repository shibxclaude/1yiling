#include "Ptz.h"
#include "api/ApiClient.h"

Ptz::Ptz(ApiClient *api, QObject *parent) : QObject(parent), m_api(api)
{
    m_repeat.setInterval(1000);
    connect(&m_repeat, &QTimer::timeout, this, &Ptz::send);
}

void Ptz::press(double channel, const QString &command)
{
    if (!m_api->canControl() || channel <= 0)
        return;
    if (m_channel && m_channel != qint64(channel))
        release();
    if (command == m_command)
        return;
    m_channel = qint64(channel);
    m_command = command;
    send();
    m_repeat.start();
    emit changed();
}

void Ptz::release()
{
    if (m_command.isEmpty())
        return;
    m_repeat.stop();
    m_command.clear();
    m_api->ptz(m_channel, "STOP", m_speed, [this](const QString &e) {
        if (!e.isEmpty())
            emit failed(e);
    });
    m_channel = 0;
    emit changed();
}

void Ptz::send()
{
    m_api->ptz(m_channel, m_command, m_speed, [this](const QString &e) {
        if (e.isEmpty() || m_command.isEmpty())
            return;
        release();
        emit failed(e);
    });
}
