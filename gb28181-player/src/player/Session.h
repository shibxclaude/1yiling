#pragma once
#include "FrameBox.h"
#include "api/Types.h"
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <functional>

class StreamWorker;

/// 第 failures 次失败后等多久重试。播放过的流多半是短暂中断，先快速重试；
/// 从未播出来的先等 12 秒（录像机路数占满时，平台约 10 秒后才挂断旧流），之后每分钟一次。
int retryDelayMs(int failures, bool everPlayed);

/// 一个窗口的播放会话：点播、拉流、中断重试。只在主线程使用，任何操作都不阻塞。
class Session : public QObject {
    Q_OBJECT
public:
    enum State { Idle, Requesting, Connecting, Playing, Waiting, Offline };
    Q_ENUM(State)

    using Reply = std::function<void(const PlayInfo &info, const QString &error)>;
    /// 每次重连都重新调用，旧地址里的令牌已经失效。
    using Request = std::function<void(const Reply &)>;
    using MakeWorker = std::function<StreamWorker *(const PlayInfo &, std::shared_ptr<FrameBox>)>;

    explicit Session(MakeWorker makeWorker, QObject *parent = nullptr);
    ~Session() override;

    void start(Request request, bool online = true);
    void stop();
    void retryNow();
    void setOnline(bool online);
    void setPaused(bool on);
    void setAudio(bool on);
    /// 已播放结束，不再重试
    void finish(const QString &message);

    State state() const { return m_state; }
    QString message() const { return m_message; }
    StreamStats stats() const { return m_stats; }
    std::shared_ptr<FrameBox> frames() const { return m_frames; }
    PlayInfo info() const { return m_info; }
    int retryInMs() const { return m_retry.isActive() ? m_retry.remainingTime() : 0; }

signals:
    void changed();
    void statsChanged();
    void audio(const QByteArray &pcm, int sampleRate);

private:
    void request();
    void connectTo(const PlayInfo &info);
    void fail(const QString &reason);
    void dropWorker();
    void set(State s, const QString &message = {});

    MakeWorker m_make;
    Request m_request;
    QPointer<StreamWorker> m_worker;
    std::shared_ptr<FrameBox> m_frames;
    State m_state = Idle;
    QString m_message;
    StreamStats m_stats;
    PlayInfo m_info;
    QTimer m_retry;
    QTimer m_stable;
    quint64 m_generation = 0; ///< 每次操作递增，迟到的结果据此丢弃
    int m_failures = 0;
    bool m_everPlayed = false;
    bool m_online = true;
    bool m_paused = false;
    bool m_audio = false;
};
