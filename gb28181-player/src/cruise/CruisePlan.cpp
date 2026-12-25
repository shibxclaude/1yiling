#include "CruisePlan.h"

int batchCount(int channels, int size) { return size > 0 ? (channels + size - 1) / size : 0; }

QVector<qint64> batch(const QVector<qint64> &channels, int size, int index)
{
    QVector<qint64> out(size, 0);
    for (int i = 0; i < size; ++i)
        out[i] = channels.value(index * size + i, 0);
    return out;
}

QVector<Move> planSwitch(const QVector<qint64> &current, const QVector<qint64> &next)
{
    QVector<qint64> now = current;
    now.resize(qMax(current.size(), next.size()));
    QVector<Move> steps;
    for (int i = 0; i < next.size(); ++i) {
        const int from = next[i] && now[i] != next[i] ? now.indexOf(next[i]) : -1;
        if (from >= 0) {
            steps.append({i, next[i], from});
            std::swap(now[i], now[from]);
        }
    }
    for (int i = 0; i < now.size(); ++i)
        if (now[i] != next.value(i, 0))
            steps.append({i, next.value(i, 0), -1});
    return steps;
}
