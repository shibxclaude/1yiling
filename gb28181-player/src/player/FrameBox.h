#pragma once
#include <QImage>
#include <QMutex>
#include <functional>
#include <memory>

extern "C" {
struct AVFrame;
}

struct FrameDeleter {
    void operator()(AVFrame *f) const;
};
using FramePtr = std::unique_ptr<AVFrame, FrameDeleter>;

/// 解码线程与显示之间只保留最新一帧：来不及显示的旧帧被覆盖，不积压延迟。
class FrameBox {
public:
    void put(FramePtr frame);
    void clear();
    /// 有比 *serial 新的内容时返回该帧的引用并更新 *serial；清空后返回空帧。没有变化返回 false。
    bool latest(quint64 *serial, FramePtr *out) const;
    QImage image() const;
    /// 有新内容时调用，可能在解码线程中。f 为空表示取消，只有当前的 owner 能取消。
    void setNotify(const void *owner, std::function<void()> f);

private:
    mutable QMutex m_mutex;
    FramePtr m_frame;
    quint64 m_serial = 1;
    std::function<void()> m_notify;
    const void *m_owner = nullptr;
};
