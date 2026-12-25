#include "Cruiser.h"

Cruiser::Cruiser(QObject *parent) : QObject(parent)
{
    m_stagger.setInterval(100);
    connect(&m_second, &QTimer::timeout, this, &Cruiser::tick);
    connect(&m_stagger, &QTimer::timeout, this, &Cruiser::flush);
    connect(&m_single, &QTimer::timeout, this, &Cruiser::replaceOne);
}

void Cruiser::setChannels(const QVector<qint64> &channels)
{
    QVector<qint64> unique; // 重复的通道会同时占两个窗口
    for (qint64 c : channels)
        if (c > 0 && !unique.contains(c))
            unique.append(c);
    if (unique == m_channels)
        return;
    m_channels = unique;
    if (m_channels.isEmpty()) {
        stop();
        return;
    }
    if (!m_screen.isEmpty())
        show(qMin(m_index, batches() - 1));
    emit changed();
}

void Cruiser::setLayout(int size)
{
    if (size == m_size)
        return;
    m_size = size;
    if (!m_screen.isEmpty())
        show(0);
    emit changed();
}

void Cruiser::setMode(Mode mode)
{
    if (mode == m_mode)
        return;
    m_mode = mode;
    if (!m_screen.isEmpty())
        show(m_index);
    emit changed();
}

void Cruiser::setStay(int seconds)
{
    m_stay = qBound(10, seconds, 600);
    m_left = qMin(m_left, m_stay);
    if (m_single.isActive())
        m_single.start(m_stay * secondMs / m_size);
    emit changed();
}

void Cruiser::setStagger(int ms) { m_stagger.setInterval(qBound(0, ms, 1000)); }

void Cruiser::start()
{
    if (m_channels.isEmpty())
        return;
    m_running = true;
    if (m_screen.isEmpty()) {
        show(qMin(m_index, batches() - 1));
    } else {
        m_second.start(secondMs);
        if (m_mode == OneByOne && batches() > 1)
            m_single.start(m_stay * secondMs / m_size);
    }
    emit changed();
}

void Cruiser::pause()
{
    m_running = false;
    m_second.stop();
    m_single.stop();
    emit changed();
}

void Cruiser::stop()
{
    pause();
    m_stagger.stop();
    m_queue.clear();
    m_screen.clear();
    m_index = 0;
    m_left = m_stay;
    emit changed();
}

void Cruiser::step(int direction)
{
    const int n = batches();
    if (n > 0)
        show(((m_index + direction) % n + n) % n);
}

QVector<qint64> Cruiser::upcoming() const
{
    const int n = batches();
    QVector<qint64> out;
    if (n > 1)
        for (qint64 c : batch(m_channels, m_size, (m_index + 1) % n))
            if (c)
                out.append(c);
    return out;
}

void Cruiser::show(int index)
{
    m_index = qMax(index, 0);
    m_left = m_stay;
    m_cursor = 0;
    m_next = (m_index + 1) * m_size < m_channels.size() ? (m_index + 1) * m_size : 0;

    // 还没轮到的切换作废，以实际画面为准重新计算
    m_queue.clear();
    for (const Move &m : planSwitch(m_screen, batch(m_channels, m_size, m_index))) {
        if (m.from >= 0 || m.channel == 0)
            apply(m); // 不产生点播，不必错开
        else
            m_queue.append(m);
    }
    m_screen.resize(m_size);
    if (m_running) {
        m_second.start(secondMs);
        if (m_mode == OneByOne && batches() > 1)
            m_single.start(m_stay * secondMs / m_size);
        else
            m_single.stop();
    }
    flush();
    if (!m_queue.isEmpty())
        m_stagger.start();
    emit changed();
}

void Cruiser::apply(const Move &m)
{
    if (m_screen.size() <= m.slot)
        m_screen.resize(m.slot + 1);
    if (m.from >= 0)
        std::swap(m_screen[m.slot], m_screen[m.from]);
    else
        m_screen[m.slot] = m.channel;
    emit move(m);
}

void Cruiser::flush()
{
    if (!m_queue.isEmpty())
        apply(m_queue.takeFirst());
    if (m_queue.isEmpty())
        m_stagger.stop();
}

void Cruiser::tick()
{
    if (batches() <= 1) {
        m_left = m_stay; // 一屏放得下，不需要切换
        return;
    }
    if (--m_left <= 0) {
        if (m_mode == WholeBatch) {
            step(1);
            return;
        }
        m_left = m_stay;
        m_index = (m_index + 1) % batches();
    }
    emit changed();
}

/// 逐窗模式：每隔 停留时间÷窗口数 换一个窗口，每个通道仍显示完整的停留时间。
void Cruiser::replaceOne()
{
    if (!m_queue.isEmpty())
        return;
    for (int tries = 0; tries < m_channels.size(); ++tries) {
        const qint64 c = m_channels[m_next];
        m_next = (m_next + 1) % m_channels.size();
        if (m_screen.contains(c))
            continue;
        const int slot = m_cursor;
        m_cursor = (m_cursor + 1) % m_size;
        apply({slot, c, -1});
        return;
    }
}
