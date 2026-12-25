#pragma once
#include "FrameBox.h"
#include "api/Types.h"
#include "core/Trust.h"
#include <QThread>
#include <QUrl>
#include <atomic>

/// 一路视频的拉流和解码，占一个线程。所有资源在 run() 返回前释放。
class StreamWorker : public QThread {
    Q_OBJECT
public:
    StreamWorker(const QUrl &url, const Trust &trust, std::shared_ptr<FrameBox> box, bool live);
    ~StreamWorker() override;
    /// 立即返回；线程随后自行结束，不再发送 failed。
    void stop() { m_stopped = true; }
    void setPaused(bool on) { m_paused = on; }
    void setAudio(bool on) { m_audio = on; }

    int idleTimeoutMs = 8000;

signals:
    void playing();
    void failed(const QString &reason);
    void stats(const StreamStats &s);
    /// 16 位单声道 PCM
    void audio(const QByteArray &pcm, int sampleRate);

protected:
    void run() override;

private:
    QString decodeLoop();

    const QUrl m_url;
    const Trust m_trust;
    const std::shared_ptr<FrameBox> m_box;
    const bool m_live;
    std::atomic<bool> m_stopped{false};
    std::atomic<bool> m_paused{false};
    std::atomic<bool> m_audio{false};
};
