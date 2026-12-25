#pragma once
#include "Wall.h"
#include "cruise/Cruiser.h"
#include "cruise/GroupStore.h"

/// 轮巡页：轮巡组、参数和一面 16 路以内的画面。
class CruiseView : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *wall READ wall CONSTANT)
    Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
    Q_PROPERTY(int group READ group WRITE setGroup NOTIFY changed)
    Q_PROPERTY(int size READ size WRITE setSize NOTIFY changed)
    Q_PROPERTY(int mode READ mode WRITE setMode NOTIFY changed)
    Q_PROPERTY(int stay READ stay WRITE setStay NOTIFY changed)
    Q_PROPERTY(bool running READ running NOTIFY changed)
    Q_PROPERTY(int left READ left NOTIFY changed)
    Q_PROPERTY(int batch READ batch NOTIFY changed)
    Q_PROPERTY(int batches READ batches NOTIFY changed)
    Q_PROPERTY(QString upcoming READ upcoming NOTIFY changed)
    Q_PROPERTY(QString note READ note NOTIFY changed)
public:
    CruiseView(ApiClient *api, Settings *settings, const Directory *directory, QObject *parent);

    QObject *wall() const { return m_wall; }
    Wall *screen() const { return m_wall; }
    QVariantList groups() const;
    int group() const { return m_group; }
    void setGroup(int i);
    int size() const { return m_wall->size(); }
    void setSize(int size);
    int mode() const;
    void setMode(int mode);
    int stay() const { return m_cruiser.stay(); }
    void setStay(int seconds);
    bool running() const { return m_cruiser.running(); }
    int left() const { return m_cruiser.left(); }
    int batch() const { return m_cruiser.batchIndex() + 1; }
    int batches() const { return m_cruiser.batches(); }
    QString upcoming() const;
    QString note() const;

    Q_INVOKABLE void toggle();
    Q_INVOKABLE void step(int direction) { m_cruiser.step(direction); }
    /// index 为 -1 表示新建；返回空表示成功，否则为原因
    Q_INVOKABLE QString save(int index, const QString &name, const QVariantList &channels);
    Q_INVOKABLE void remove(int index);

    void resume() { m_wanted = true; } ///< 拿到设备列表后自动开始
    void setActive(bool on);
    void refresh();

signals:
    void changed();

private:
    void load();

    Settings *m_settings;
    const Directory *m_directory;
    Wall *m_wall;
    Cruiser m_cruiser;
    GroupStore m_store;
    QVector<CruiseGroup> m_groups;
    int m_group = 0;
    int m_missing = 0;
    bool m_active = false;
    bool m_wanted = false; ///< 用户要求轮巡；切到别的页面再回来时据此继续
};
