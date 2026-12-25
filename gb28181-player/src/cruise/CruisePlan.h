#pragma once
#include <QVector>

/// 把某个窗口换成某个通道。from >= 0 时该通道已在屏上，与窗口 from 对调画面即可，不重新点播。channel 为 0 表示清空。
struct Move {
    int slot = 0;
    qint64 channel = 0;
    int from = -1;
    bool operator==(const Move &o) const { return slot == o.slot && channel == o.channel && from == o.from; }
};

int batchCount(int channels, int size);
/// 第 index 批，长度总是 size，不足的位置为 0。
QVector<qint64> batch(const QVector<qint64> &channels, int size, int index);
/// 从 current 变为 next 需要的步骤，须按顺序执行；对调排在最前，不变的窗口不出现。
QVector<Move> planSwitch(const QVector<qint64> &current, const QVector<qint64> &next);
