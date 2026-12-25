#include "Tile.h"

Tile::Tile(Session *session, QObject *parent) : QObject(parent) { attach(session); }

void Tile::attach(Session *s)
{
    if (m_session)
        m_session->disconnect(this);
    m_session = s;
    connect(s, &Session::changed, this, &Tile::changed);
    connect(s, &Session::changed, this, &Tile::statsChanged);
    connect(s, &Session::statsChanged, this, &Tile::statsChanged);
}

void Tile::setChannel(qint64 id, const QString &name)
{
    if (id == m_channel && name == m_name)
        return;
    m_channel = id;
    m_name = name;
    emit changed();
}

void Tile::swap(Tile *a, Tile *b)
{
    Session *sa = a->m_session, *sb = b->m_session;
    a->attach(sb);
    b->attach(sa);
    std::swap(a->m_channel, b->m_channel);
    std::swap(a->m_name, b->m_name);
    std::swap(a->running, b->running);
    for (Tile *t : {a, b}) {
        emit t->sessionChanged();
        emit t->changed();
        emit t->statsChanged();
    }
}

QString Tile::message() const
{
    if (!m_channel)
        return {};
    switch (m_session->state()) {
    case Session::Requesting:
    case Session::Connecting:
        return QStringLiteral("正在连接");
    case Session::Offline:
    case Session::Waiting:
    case Session::Idle:
        return m_session->message();
    default:
        return {};
    }
}

QString Tile::hint() const
{
    if (m_session->state() == Session::Offline)
        return QStringLiteral("恢复在线后自动播放");
    if (m_session->state() == Session::Waiting)
        return QStringLiteral("稍后自动重试");
    return {};
}

QString Tile::brief() const
{
    const auto s = m_session->stats();
    return playing() && s.width ? QStringLiteral("%1×%2  %3 帧/秒").arg(s.width).arg(s.height).arg(qRound(s.fps)) : QString();
}

QString Tile::detail() const
{
    const auto s = m_session->stats();
    if (!playing() || !s.width)
        return {};
    return brief() + QStringLiteral("  %1 kbps  %2  本机延迟 %3 毫秒").arg(s.kbps).arg(s.codec).arg(s.delayMs);
}
