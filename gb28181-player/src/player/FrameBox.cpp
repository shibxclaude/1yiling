#include "FrameBox.h"
#include <QMutexLocker>

extern "C" {
#include <libavutil/frame.h>
#include <libswscale/swscale.h>
}

void FrameDeleter::operator()(AVFrame *f) const { av_frame_free(&f); }

void FrameBox::put(FramePtr frame)
{
    QMutexLocker lock(&m_mutex);
    m_frame.swap(frame);
    ++m_serial;
    if (m_notify)
        m_notify();
}

void FrameBox::clear() { put(nullptr); }

bool FrameBox::latest(quint64 *serial, FramePtr *out) const
{
    QMutexLocker lock(&m_mutex);
    if (*serial == m_serial)
        return false;
    *serial = m_serial;
    out->reset(m_frame ? av_frame_clone(m_frame.get()) : nullptr);
    return true;
}

QImage FrameBox::image() const
{
    quint64 serial = 0;
    FramePtr f;
    latest(&serial, &f);
    if (!f)
        return {};
    QImage img(f->width, f->height, QImage::Format_RGB32);
    SwsContext *sws = sws_getContext(f->width, f->height, AVPixelFormat(f->format), f->width, f->height, AV_PIX_FMT_BGRA, SWS_BILINEAR,
                                     nullptr, nullptr, nullptr);
    if (!sws)
        return {};
    uint8_t *dst[] = {img.bits()};
    int stride[] = {int(img.bytesPerLine())};
    sws_scale(sws, f->data, f->linesize, 0, f->height, dst, stride);
    sws_freeContext(sws);
    return img;
}

void FrameBox::setNotify(const void *owner, std::function<void()> f)
{
    QMutexLocker lock(&m_mutex);
    if (!f && owner != m_owner)
        return; // 已经交给别的窗口显示
    m_owner = f ? owner : nullptr;
    m_notify = std::move(f);
}
