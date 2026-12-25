#include "VideoItem.h"
#include <QOpenGLFramebufferObject>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QQuickWindow>

extern "C" {
#include <libavutil/frame.h>
}

namespace {
const char *Vertex = R"(
attribute vec2 pos;
uniform vec2 scale;
varying vec2 uv;
void main() {
    uv = pos;
    gl_Position = vec4((pos * 2.0 - 1.0) * scale, 0.0, 1.0);
})";
const char *Fragment = R"(
#ifdef GL_ES
precision mediump float;
#endif
varying vec2 uv;
uniform sampler2D ty;
uniform sampler2D tu;
uniform sampler2D tv;
uniform vec3 used; // 每行末尾有对齐用的填充，只取有效宽度
uniform mat3 matrix;
uniform vec3 offset;
void main() {
    vec3 yuv = vec3(texture2D(ty, vec2(uv.x * used.x, uv.y)).r,
                    texture2D(tu, vec2(uv.x * used.y, uv.y)).r,
                    texture2D(tv, vec2(uv.x * used.z, uv.y)).r) - offset;
    gl_FragColor = vec4(clamp(matrix * yuv, 0.0, 1.0), 1.0);
})";

class Renderer : public QQuickFramebufferObject::Renderer, protected QOpenGLFunctions {
public:
    ~Renderer() override
    {
        if (m_textures[0])
            glDeleteTextures(3, m_textures);
    }

    void synchronize(QQuickFramebufferObject *item) override
    {
        auto *v = static_cast<VideoItem *>(item);
        v->rendered();
        m_fill = v->fill();
        if (v->frames() != m_box) {
            m_box = v->frames();
            m_serial = 0;
            m_has = false;
        }
        FramePtr f;
        if (m_box && m_box->latest(&m_serial, &f)) {
            m_frame = std::move(f);
            m_has = m_frame != nullptr;
            m_upload = m_has;
        }
    }

    void render() override
    {
        if (!m_program)
            init();
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_BLEND);
        glDisable(GL_SCISSOR_TEST);
        glClearColor(5 / 255.f, 9 / 255.f, 10 / 255.f, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        if (m_upload)
            upload();
        if (!m_has || !m_program->isLinked())
            return;

        const QSize view = framebufferObject()->size();
        const float ratio = (float(view.width()) / view.height()) / (float(m_size.width()) / m_size.height());
        QVector2D scale(1, 1);
        if ((ratio > 1) != m_fill)
            scale.setX(1 / ratio);
        else
            scale.setY(ratio);

        m_program->bind();
        m_program->setUniformValue("scale", scale);
        m_program->setUniformValue("used", m_used);
        m_program->setUniformValue("matrix", m_matrix);
        m_program->setUniformValue("offset", m_offset);
        for (int i = 0; i < 3; ++i) {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, m_textures[i]);
        }
        static const float quad[] = {0, 0, 1, 0, 0, 1, 1, 1};
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        m_program->enableAttributeArray("pos");
        m_program->setAttributeArray("pos", quad, 2);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        m_program->disableAttributeArray("pos");
        m_program->release();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
    }

private:
    void init()
    {
        initializeOpenGLFunctions();
        m_program.reset(new QOpenGLShaderProgram);
        m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, Vertex);
        m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, Fragment);
        if (!m_program->link())
            qCritical("显示组件初始化失败：%s", qUtf8Printable(m_program->log()));
        m_program->bind();
        m_program->setUniformValue("ty", 0);
        m_program->setUniformValue("tu", 1);
        m_program->setUniformValue("tv", 2);
        m_program->release();
        glGenTextures(3, m_textures);
        for (GLuint t : m_textures) {
            glBindTexture(GL_TEXTURE_2D, t);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
    }

    void upload()
    {
        const AVFrame *f = m_frame.get();
        m_size = QSize(f->width, f->height);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        for (int i = 0; i < 3; ++i) {
            const int w = i ? (f->width + 1) / 2 : f->width;
            const int h = i ? (f->height + 1) / 2 : f->height;
            const int stride = f->linesize[i];
            glBindTexture(GL_TEXTURE_2D, m_textures[i]);
            // 按整行宽度上传，避免逐行复制；OpenGL ES 2 不支持指定行长度
            if (m_strides[i] != stride || m_heights[i] != h) {
                glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, stride, h, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, f->data[i]);
                m_strides[i] = stride;
                m_heights[i] = h;
            } else {
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, stride, h, GL_LUMINANCE, GL_UNSIGNED_BYTE, f->data[i]);
            }
            m_used[i] = stride > w ? (w - 0.5f) / stride : 1.f;
        }
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

        const bool full = f->color_range == AVCOL_RANGE_JPEG || f->format == AV_PIX_FMT_YUVJ420P;
        const bool hd = f->colorspace == AVCOL_SPC_BT709 || (f->colorspace == AVCOL_SPC_UNSPECIFIED && f->height >= 720);
        const float kr = hd ? 0.2126f : 0.299f, kb = hd ? 0.0722f : 0.114f, kg = 1 - kr - kb;
        const float y = full ? 1.f : 255.f / 219, c = full ? 1.f : 255.f / 224;
        const float values[] = {y, 0,                              2 * (1 - kr) * c,
                                y, -2 * kb * (1 - kb) / kg * c,    -2 * kr * (1 - kr) / kg * c,
                                y, 2 * (1 - kb) * c,               0};
        m_matrix = QMatrix3x3(values);
        m_offset = QVector3D(full ? 0 : 16 / 255.f, 128 / 255.f, 128 / 255.f);
        m_frame.reset(); // 已在显存中，尽早还给解码器
        m_upload = false;
    }

    std::shared_ptr<FrameBox> m_box;
    quint64 m_serial = 0;
    FramePtr m_frame;
    bool m_has = false, m_upload = false, m_fill = false;
    QSize m_size;
    QVector3D m_used, m_offset;
    QMatrix3x3 m_matrix;
    int m_strides[3] = {}, m_heights[3] = {};
    GLuint m_textures[3] = {};
    std::unique_ptr<QOpenGLShaderProgram> m_program;
};
}

VideoItem::VideoItem(QQuickItem *parent) : QQuickFramebufferObject(parent)
{
    setMirrorVertically(false);
    connect(this, &VideoItem::fillChanged, this, [this] { update(); });
}

VideoItem::~VideoItem()
{
    if (m_frames)
        m_frames->setNotify(this, nullptr);
}

QQuickFramebufferObject::Renderer *VideoItem::createRenderer() const { return new ::Renderer; }

void VideoItem::setTile(QObject *tile)
{
    if (tile == m_tile)
        return;
    if (m_tile)
        m_tile->disconnect(this);
    m_tile = qobject_cast<Tile *>(tile);
    if (m_tile)
        connect(m_tile, &Tile::sessionChanged, this, &VideoItem::attach);
    attach();
    emit tileChanged();
}

void VideoItem::attach()
{
    if (m_frames)
        m_frames->setNotify(this, nullptr);
    m_frames = m_tile ? m_tile->session()->frames() : nullptr;
    if (m_frames)
        m_frames->setNotify(this, [this] {
            if (!m_pending.exchange(true)) // 已经排了一次刷新就不再排
                QMetaObject::invokeMethod(this, "update", Qt::QueuedConnection);
        });
    m_pending = false;
    update();
}
