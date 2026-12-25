#pragma once
#include "CruisePlan.h"
#include <QObject>
#include <QTimer>

/// 轮巡调度：决定何时把哪个通道放到哪个窗口，不涉及播放。
class Cruiser : public QObject {
    Q_OBJECT
public:
    enum Mode { WholeBatch, OneByOne };

    explicit Cruiser(QObject *parent = nullptr);

    void setChannels(const QVector<qint64> &channels); ///< 已去掉不存在的通道
    void setLayout(int size);
    void setMode(Mode mode);
    void setStay(int seconds); ///< 10–600
    void setStagger(int ms);

    void start();
    void pause();
    void stop();
    void step(int direction);

    bool running() const { return m_running; }
    int left() const { return m_left; }
    int stay() const { return m_stay; }
    int batchIndex() const { return m_index; }
    int batches() const { return batchCount(m_channels.size(), m_size); }
    QVector<qint64> upcoming() const;
    QVector<qint64> screen() const { return m_screen; }

    int secondMs = 1000; ///< 测试时缩短

signals:
    void move(const Move &m);
    void changed();

private:
    void show(int index);
    void replaceOne();
    void tick();
    void flush();
    void apply(const Move &m);

    QVector<qint64> m_channels;
    QVector<qint64> m_screen; ///< 各窗口当前的通道，不含排队中的切换
    QVector<Move> m_queue;
    int m_size = 16;
    Mode m_mode = WholeBatch;
    int m_stay = 60;
    int m_index = 0;
    int m_left = 60;
    int m_cursor = 0;  ///< 逐窗模式下一个要换的窗口
    int m_next = 0;    ///< 逐窗模式下一个要上屏的通道
    bool m_running = false;
    QTimer m_second;
    QTimer m_stagger;
    QTimer m_single;
};
