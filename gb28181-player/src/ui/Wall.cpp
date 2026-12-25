#include "Wall.h"
#include "Settings.h"
#include "player/StreamWorker.h"

Session *makeSession(ApiClient *api, bool live, QObject *parent)
{
    return new Session([api, live](const PlayInfo &info, std::shared_ptr<FrameBox> box) {
        return new StreamWorker(api->mediaUrl(info), api->trust(), box, live);
    }, parent);
}

Wall::Wall(ApiClient *api, Settings *settings, const Directory *directory, QObject *parent)
    : QObject(parent), m_api(api), m_settings(settings), m_directory(directory)
{
    for (int i = 0; i < Max; ++i) {
        m_tiles.append(new Tile(makeSession(api, true, this), this));
        connect(m_tiles[i], &Tile::changed, this, &Wall::playingChanged);
    }
}

QList<QObject *> Wall::tiles() const
{
    QList<QObject *> list;
    for (Tile *t : m_tiles)
        list.append(t);
    return list;
}

int Wall::playing() const
{
    int n = 0;
    for (const Tile *t : m_tiles)
        n += t->playing();
    return n;
}

QVariantList Wall::shown() const
{
    QVariantList list;
    for (int i = 0; i < Max; ++i)
        if (visible(i))
            list.append(i);
    return list;
}

QVector<qint64> Wall::channels() const
{
    QVector<qint64> list;
    for (const Tile *t : m_tiles)
        list.append(t->channelId());
    return list;
}

void Wall::restore(const QVector<qint64> &channels, int size)
{
    m_size = QVector<int>{1, 4, 9, 16}.contains(size) ? size : 4;
    m_selected = 0;
    for (int i = 0; i < Max; ++i)
        m_tiles[i]->setChannel(channels.value(i, 0), {});
    refresh();
    emit changed();
}

void Wall::setSize(int size)
{
    if (size == m_size)
        return;
    if (size == 1)
        m_before = m_size;
    m_size = size;
    if (!visible(m_selected))
        m_selected = 0;
    refresh();
    emit changed();
}

void Wall::select(int i)
{
    if (i < 0 || i >= Max || i == m_selected)
        return;
    m_selected = i;
    refresh();
    emit changed();
}

void Wall::toggleZoom(int slot)
{
    if (m_size == 1) {
        setSize(m_before);
    } else {
        m_selected = slot;
        setSize(1);
    }
}

void Wall::assign(int slot, double channel)
{
    if (slot < 0 || slot >= Max)
        return;
    const auto id = qint64(channel);
    if (id) {
        const int old = channels().indexOf(id);
        if (old == slot)
            return;
        if (old >= 0) {
            swap(slot, old); // 同一通道只占一个窗口，画面直接移过来
            refresh();
            emit changed();
            return;
        }
    }
    m_tiles[slot]->setChannel(id, m_directory->channels.value(id).name);
    refresh();
    emit changed();
}

void Wall::place(double channel)
{
    const int old = channels().indexOf(qint64(channel));
    if (old >= 0 && visible(old)) {
        select(old);
        return;
    }
    assign(m_selected, channel);
    if (m_size > 1)
        for (int i = 0; i < m_size; ++i)
            if (!m_tiles[i]->channelId()) {
                select(i);
                break;
            }
}

void Wall::clear()
{
    for (Tile *t : m_tiles)
        t->setChannel(0, {});
    m_selected = 0;
    refresh();
    emit changed();
}

void Wall::swap(int a, int b)
{
    if (a != b)
        Tile::swap(m_tiles[a], m_tiles[b]);
}

void Wall::setActive(bool on)
{
    m_active = on;
    refresh();
}

void Wall::refresh()
{
    for (int i = 0; i < Max; ++i) {
        Tile *t = m_tiles[i];
        const qint64 id = t->channelId();
        const auto entry = m_directory->channels.value(id);
        if (id && !entry.name.isEmpty())
            t->setChannel(id, entry.name);
        if (!m_active || !visible(i) || !id || entry.name.isEmpty()) {
            if (!t->running.isEmpty()) {
                t->running.clear();
                t->session()->stop();
            }
            continue;
        }
        const bool sub = m_size > 1 && entry.subStream && m_settings->quality() == 0;
        const QString want = QStringLiteral("%1/%2").arg(id).arg(sub);
        if (t->running == want) {
            t->session()->setOnline(entry.online);
            continue;
        }
        t->running = want;
        t->session()->start([api = m_api, id, sub](const Session::Reply &reply) { api->play(id, sub, reply); }, entry.online);
    }
}
