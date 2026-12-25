#include "StreamWorker.h"
#include "HttpFlvSource.h"
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QSet>
#include <map>

extern "C" {
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/pixdesc.h>
#include <libswresample/swresample.h>
#include <libswscale/swscale.h>
}

namespace {
QSet<StreamWorker *> workers; // 只在主线程访问

/// Session 停止拉流时不等线程结束。程序退出前必须等，否则线程还在用已销毁的 OpenSSL、Qt 全局资源。
void stopAll()
{
    for (StreamWorker *w : qAsConst(workers))
        w->stop();
    for (StreamWorker *w : qAsConst(workers))
        w->wait();
}

constexpr int IoBuffer = 32 * 1024;
constexpr int MaxLagMs = 1000; ///< 积压超过这么多就跳到下一个关键帧

struct CodecFree { void operator()(AVCodecContext *c) const { avcodec_free_context(&c); } };
struct FormatFree { void operator()(AVFormatContext *c) const { avformat_close_input(&c); } };
struct IoFree {
    void operator()(AVIOContext *c) const
    {
        av_freep(&c->buffer);
        avio_context_free(&c);
    }
};
struct PacketFree { void operator()(AVPacket *p) const { av_packet_free(&p); } };
struct SwsFree { void operator()(SwsContext *s) const { sws_freeContext(s); } };
struct SwrFree { void operator()(SwrContext *s) const { swr_free(&s); } };

using CodecPtr = std::unique_ptr<AVCodecContext, CodecFree>;

int readPacket(void *opaque, uint8_t *buf, int size)
{
    const int n = static_cast<HttpFlvSource *>(opaque)->read(reinterpret_cast<char *>(buf), size);
    return n > 0 ? n : AVERROR_EOF;
}

CodecPtr openDecoder(const AVCodecParameters *par)
{
    const AVCodec *codec = avcodec_find_decoder(par->codec_id);
    if (!codec)
        return nullptr;
    CodecPtr ctx(avcodec_alloc_context3(codec));
    if (!ctx || avcodec_parameters_to_context(ctx.get(), par) < 0)
        return nullptr;
    // 高分辨率单靠一个线程来不及；按片并行不增加延迟
    ctx->thread_count = par->width * par->height > 1280 * 720 ? 2 : 1;
    ctx->thread_type = FF_THREAD_SLICE;
    ctx->flags |= AV_CODEC_FLAG_LOW_DELAY;
    return avcodec_open2(ctx.get(), codec, nullptr) < 0 ? nullptr : std::move(ctx);
}

/// 显示端只处理 8 位 4:2:0，其余格式先转换。
class Converter {
public:
    FramePtr operator()(FramePtr in)
    {
        if (in->format == AV_PIX_FMT_YUV420P || in->format == AV_PIX_FMT_YUVJ420P)
            return in;
        FramePtr out(av_frame_alloc());
        out->format = AV_PIX_FMT_YUV420P;
        out->width = in->width;
        out->height = in->height;
        out->color_range = in->color_range;
        out->colorspace = in->colorspace;
        if (av_frame_get_buffer(out.get(), 0) < 0)
            return nullptr;
        m_sws.reset(sws_getCachedContext(m_sws.release(), in->width, in->height, AVPixelFormat(in->format), out->width, out->height,
                                         AV_PIX_FMT_YUV420P, SWS_BILINEAR, nullptr, nullptr, nullptr));
        if (!m_sws)
            return nullptr;
        sws_scale(m_sws.get(), in->data, in->linesize, 0, in->height, out->data, out->linesize);
        return out;
    }

private:
    std::unique_ptr<SwsContext, SwsFree> m_sws;
};

/// 转成 16 位单声道；输入格式变化时重建。
class Resampler {
public:
    QByteArray operator()(const AVFrame *f)
    {
        if (!m_swr || f->sample_rate != m_rate || f->format != m_format || f->ch_layout.nb_channels != m_channels) {
            const AVChannelLayout mono = AV_CHANNEL_LAYOUT_MONO;
            SwrContext *swr = nullptr;
            if (swr_alloc_set_opts2(&swr, &mono, AV_SAMPLE_FMT_S16, f->sample_rate, &f->ch_layout, AVSampleFormat(f->format), f->sample_rate, 0,
                                    nullptr) < 0)
                return {};
            m_swr.reset(swr);
            if (swr_init(swr) < 0) {
                m_swr.reset();
                return {};
            }
            m_rate = f->sample_rate;
            m_format = f->format;
            m_channels = f->ch_layout.nb_channels;
        }
        QByteArray pcm((f->nb_samples + 64) * 2, Qt::Uninitialized);
        auto *out = reinterpret_cast<uint8_t *>(pcm.data());
        const int n = swr_convert(m_swr.get(), &out, f->nb_samples + 64, const_cast<const uint8_t **>(f->extended_data), f->nb_samples);
        pcm.resize(qMax(n, 0) * 2);
        return pcm;
    }

private:
    std::unique_ptr<SwrContext, SwrFree> m_swr;
    int m_rate = 0, m_format = -1, m_channels = 0;
};
}

StreamWorker::StreamWorker(const QUrl &url, const Trust &trust, std::shared_ptr<FrameBox> box, bool live)
    : m_url(url), m_trust(trust), m_box(std::move(box)), m_live(live)
{
    qRegisterMetaType<StreamStats>();
    av_log_set_level(AV_LOG_FATAL); // 坏包很常见，逐条记录会淹没日志
    static const bool once = (qAddPostRoutine(stopAll), true);
    Q_UNUSED(once)
    workers.insert(this);
}

StreamWorker::~StreamWorker()
{
    stop();
    wait();
    workers.remove(this);
}

void StreamWorker::run()
{
    const QString reason = decodeLoop();
    if (!m_stopped)
        emit failed(reason);
}

QString StreamWorker::decodeLoop()
{
    HttpFlvSource source(m_stopped, m_paused);
    source.idleTimeoutMs = idleTimeoutMs;
    QString error;
    if (!source.open(m_url, m_trust, &error))
        return error;

    std::unique_ptr<AVIOContext, IoFree> io(
        avio_alloc_context(static_cast<uint8_t *>(av_malloc(IoBuffer)), IoBuffer, 0, &source, readPacket, nullptr, nullptr));
    AVFormatContext *raw = avformat_alloc_context();
    raw->pb = io.get();
    raw->flags |= AVFMT_FLAG_CUSTOM_IO | AVFMT_FLAG_NOBUFFER;
    raw->probesize = 512 * 1024;
    raw->max_analyze_duration = AV_TIME_BASE / 2;
    const auto reason = [&](const char *fallback) { return source.error().isEmpty() ? QString::fromUtf8(fallback) : source.error(); };
    if (avformat_open_input(&raw, nullptr, av_find_input_format("flv"), nullptr) < 0) // 失败时已释放 raw
        return reason("视频格式无法识别");
    std::unique_ptr<AVFormatContext, FormatFree> format(raw);
    if (avformat_find_stream_info(raw, nullptr) < 0)
        return reason("视频格式无法识别");

    std::map<int, CodecPtr> decoders; // 中途换编码时会出现新的流，用到时再打开
    std::unique_ptr<AVPacket, PacketFree> packet(av_packet_alloc());
    FramePtr frame(av_frame_alloc());
    Converter convert;
    Resampler resample;
    bool shown = false;
    bool skipping = false;
    QElapsedTimer clock, second;
    clock.start();
    second.start();
    qint64 base = 0; // 到达时间与时间戳之差的最小值，即没有积压时的基准
    bool hasBase = false;
    int frames = 0;
    qint64 bytes = source.total();
    StreamStats st;

    while (!m_stopped) {
        av_packet_unref(packet.get());
        const int r = av_read_frame(raw, packet.get());
        if (r == AVERROR(EAGAIN))
            continue;
        if (r < 0)
            return reason("视频中断");
        const AVStream *stream = raw->streams[packet->stream_index];
        const auto type = stream->codecpar->codec_type;
        const bool video = type == AVMEDIA_TYPE_VIDEO;
        if (!video && !(type == AVMEDIA_TYPE_AUDIO && m_audio))
            continue;

        if (video && packet->dts != AV_NOPTS_VALUE) {
            const qint64 offset = clock.elapsed() - av_rescale_q(packet->dts, stream->time_base, AVRational{1, 1000});
            // 时间戳跳变（设备校时、回放换段）时重新取基准
            if (!hasBase || offset < base || offset - base > 10000) {
                base = offset;
                hasBase = true;
            }
            st.delayMs = int(offset - base);
            if (m_live && st.delayMs > MaxLagMs)
                skipping = true;
        }
        if (video && skipping) {
            if (!(packet->flags & AV_PKT_FLAG_KEY))
                continue;
            skipping = false;
            hasBase = false;
        }

        auto it = decoders.find(packet->stream_index);
        if (it == decoders.end())
            it = decoders.emplace(packet->stream_index, openDecoder(stream->codecpar)).first;
        AVCodecContext *ctx = it->second.get();
        if (!ctx) {
            if (video)
                return QStringLiteral("不支持的视频编码：%1").arg(QString::fromLatin1(avcodec_get_name(stream->codecpar->codec_id)));
            continue;
        }
        if (avcodec_send_packet(ctx, packet.get()) < 0)
            continue; // 单个坏包不影响后面
        while (!m_stopped && avcodec_receive_frame(ctx, frame.get()) == 0) {
            if (!video) {
                const QByteArray pcm = resample(frame.get());
                if (!pcm.isEmpty())
                    emit audio(pcm, frame->sample_rate);
                continue;
            }
            st.width = frame->width;
            st.height = frame->height;
            st.codec = QString::fromLatin1(avcodec_get_name(ctx->codec_id)).toUpper();
            FramePtr ready = convert(std::move(frame));
            frame.reset(av_frame_alloc());
            if (!ready)
                continue;
            ++frames;
            m_box->put(std::move(ready));
            if (!shown) {
                shown = true;
                emit playing();
            }
        }
        if (second.elapsed() >= 1000) {
            const double sec = second.restart() / 1000.0;
            st.fps = frames / sec;
            st.kbps = int((source.total() - bytes) * 8 / 1000 / sec);
            bytes = source.total();
            frames = 0;
            emit stats(st);
        }
    }
    return {};
}
