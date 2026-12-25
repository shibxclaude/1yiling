#pragma once
#include "Tile.h"
#include "Wall.h"
#include <QDate>
#include <QElapsedTimer>
#include <QTimer>

/// 录像回放：一个窗口。平台只支持从某个时间开始播放，拖动时间轴即重新发起回放。
class PlaybackView : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *tile READ tile CONSTANT)
    Q_PROPERTY(double channel READ channel NOTIFY changed)
    Q_PROPERTY(QString date READ date WRITE setDate NOTIFY changed)
    Q_PROPERTY(QVariantList segments READ segments NOTIFY changed)
    Q_PROPERTY(int second READ second NOTIFY secondChanged) ///< 当天第几秒
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(bool paused READ paused NOTIFY changed)
    Q_PROPERTY(double speed READ speed WRITE setSpeed NOTIFY changed)
    Q_PROPERTY(bool loading READ loading NOTIFY changed)
    Q_PROPERTY(QString note READ note NOTIFY changed)
public:
    PlaybackView(ApiClient *api, const Directory *directory, QObject *parent);

    QObject *tile() const { return m_tile; }
    Tile *window() const { return m_tile; }
    double channel() const { return double(m_channel); }
    QString date() const { return m_date.toString("yyyy-MM-dd"); }
    void setDate(const QString &date);
    QVariantList segments() const;
    int second() const;
    bool running() const { return m_running; }
    bool paused() const { return m_paused; }
    double speed() const { return m_speed; }
    void setSpeed(double speed);
    bool loading() const { return m_loading; }
    QString note() const { return m_note; }

    Q_INVOKABLE void open(double channel);
    Q_INVOKABLE void seek(int second);
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void nextSegment();
    void finished(const QString &stream);
    void stop();
    void setActive(bool on);

signals:
    void changed();
    void secondChanged();
    void failed(const QString &reason);

private:
    void query();
    void play();
    void hold(); ///< 把推算的时间固定下来

    ApiClient *m_api;
    const Directory *m_directory;
    Tile *m_tile;
    QString m_player;
    qint64 m_channel = 0;
    QDate m_date;
    QVector<RecordItem> m_items;
    int m_second = 0;
    QElapsedTimer m_clock;
    QTimer m_tick;
    QTimer m_seek;
    bool m_running = false, m_paused = false, m_loading = false, m_active = false;
    double m_speed = 1;
    QString m_note;
    quint64 m_query = 0;
};
