#pragma once
#include "Tile.h"
#include <QPointer>
#include <QQuickFramebufferObject>
#include <atomic>

/// 用 OpenGL 显示一个窗口的最新一帧。
class VideoItem : public QQuickFramebufferObject {
    Q_OBJECT
    Q_PROPERTY(QObject *tile READ tile WRITE setTile NOTIFY tileChanged)
    Q_PROPERTY(bool fill MEMBER m_fill NOTIFY fillChanged)
public:
    explicit VideoItem(QQuickItem *parent = nullptr);
    ~VideoItem() override;
    Renderer *createRenderer() const override;

    QObject *tile() const { return m_tile; }
    void setTile(QObject *tile);
    std::shared_ptr<FrameBox> frames() const { return m_frames; }
    bool fill() const { return m_fill; }
    void rendered() const { m_pending = false; }

signals:
    void tileChanged();
    void fillChanged();

private:
    void attach();

    QPointer<Tile> m_tile;
    std::shared_ptr<FrameBox> m_frames;
    bool m_fill = false;
    mutable std::atomic<bool> m_pending{false};
};
