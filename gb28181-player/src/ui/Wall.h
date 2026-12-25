#pragma once
#include "Tile.h"
#include "api/ApiClient.h"
#include <QHash>
#include <QVariant>

class Settings;

/// 设备和通道的最新情况，供各页面查询。
struct Directory {
    struct Entry {
        QString name;
        QString device;
        bool online = false;
        bool subStream = false;
    };
    QHash<qint64, Entry> channels;
};

/// 一组画面窗口。根据“每个窗口放什么、是否可见”决定哪些会话需要点播，其余全部停止。
class Wall : public QObject {
    Q_OBJECT
    Q_PROPERTY(QList<QObject *> tiles READ tiles CONSTANT)
    Q_PROPERTY(int size READ size WRITE setSize NOTIFY changed)
    Q_PROPERTY(int selected READ selected WRITE select NOTIFY changed)
    Q_PROPERTY(QObject *current READ current NOTIFY changed)
    Q_PROPERTY(int playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(QVariantList shown READ shown NOTIFY changed)
public:
    static constexpr int Max = 16;
    Wall(ApiClient *api, Settings *settings, const Directory *directory, QObject *parent);

    QList<QObject *> tiles() const;
    Tile *tile(int i) const { return m_tiles.value(i); }
    int size() const { return m_size; }
    void setSize(int size);
    int selected() const { return m_selected; }
    Q_INVOKABLE void select(int i);
    QObject *current() const { return m_tiles[m_selected]; }
    int playing() const;
    QVariantList shown() const;

    Q_INVOKABLE void assign(int slot, double channel);
    /// 放到选中的窗口，再选中下一个空窗口，便于连续点选
    Q_INVOKABLE void place(double channel);
    Q_INVOKABLE void clear();
    /// 单画面与原来的分屏之间切换
    Q_INVOKABLE void toggleZoom(int slot);
    void swap(int a, int b);

    void setActive(bool on); ///< 页面不显示时停止全部视频，回来后恢复
    void refresh();          ///< 设备信息或设置变化后重新核对
    QVector<qint64> channels() const;
    void restore(const QVector<qint64> &channels, int size);

signals:
    void changed();
    void playingChanged();

private:
    bool visible(int i) const { return m_size == 1 ? i == m_selected : i < m_size; }

    ApiClient *m_api;
    Settings *m_settings;
    const Directory *m_directory;
    QVector<Tile *> m_tiles;
    int m_size = 4;
    int m_before = 4;
    int m_selected = 0;
    bool m_active = false;
};

/// 创建会话，拉流地址和证书取自 api。
Session *makeSession(ApiClient *api, bool live, QObject *parent);
