#include "CruiseView.h"
#include "Settings.h"

CruiseView::CruiseView(ApiClient *api, Settings *settings, const Directory *directory, QObject *parent)
    : QObject(parent), m_settings(settings), m_directory(directory), m_wall(new Wall(api, settings, directory, this)),
      m_store(settings->dir() + "/cruise.json"), m_groups(m_store.load())
{
    m_group = qBound(0, settings->get("cruise/group", 0).toInt(), qMax(0, m_groups.size() - 1));
    m_wall->restore({}, settings->get("cruise/size", 16).toInt());
    m_cruiser.setLayout(m_wall->size());
    m_cruiser.setMode(settings->get("cruise/mode", 0).toInt() ? Cruiser::OneByOne : Cruiser::WholeBatch);
    m_cruiser.setStay(settings->get("cruise/stay", 60).toInt());
    connect(&m_cruiser, &Cruiser::move, this, [this](const Move &m) {
        if (m.from >= 0)
            m_wall->swap(m.slot, m.from);
        else
            m_wall->assign(m.slot, double(m.channel));
    });
    connect(&m_cruiser, &Cruiser::changed, this, &CruiseView::changed);
}

QVariantList CruiseView::groups() const
{
    QVariantList list;
    for (const auto &g : m_groups) {
        QVariantList ids;
        for (qint64 c : g.channels)
            ids.append(double(c));
        list.append(QVariantMap{{"name", g.name}, {"channels", ids}});
    }
    return list;
}

void CruiseView::load()
{
    // 已删除的通道跳过，但仍保留在组里：设备可能只是暂时重新添加
    QVector<qint64> known;
    m_missing = 0;
    for (qint64 c : m_groups.value(m_group).channels) {
        if (m_directory->channels.contains(c))
            known.append(c);
        else
            ++m_missing;
    }
    m_cruiser.setStagger(m_settings->stagger());
    m_cruiser.setChannels(known);
    emit changed();
}

void CruiseView::setGroup(int i)
{
    if (i < 0 || i >= m_groups.size() || i == m_group)
        return;
    const bool run = running();
    m_group = i;
    m_settings->set("cruise/group", i);
    if (run)
        m_cruiser.pause();
    load();
    if (run)
        m_cruiser.start();
}

void CruiseView::setSize(int size)
{
    m_settings->set("cruise/size", size);
    m_wall->setSize(size);
    m_cruiser.setLayout(size);
    emit changed();
}

int CruiseView::mode() const { return m_settings->get("cruise/mode", 0).toInt(); }

void CruiseView::setMode(int mode)
{
    m_settings->set("cruise/mode", mode);
    m_cruiser.setMode(mode ? Cruiser::OneByOne : Cruiser::WholeBatch);
    emit changed();
}

void CruiseView::setStay(int seconds)
{
    m_cruiser.setStay(seconds);
    m_settings->set("cruise/stay", m_cruiser.stay());
}

QString CruiseView::upcoming() const
{
    QStringList names;
    for (qint64 c : m_cruiser.upcoming())
        names.append(m_directory->channels.value(c).name);
    return names.join(QStringLiteral("、"));
}

QString CruiseView::note() const
{
    if (m_groups.isEmpty())
        return QStringLiteral("还没有轮巡组。新建一个，选好要轮流显示的通道。");
    if (m_cruiser.batches() == 0)
        return m_directory->channels.isEmpty() ? QStringLiteral("正在获取设备列表") : QStringLiteral("这个轮巡组里没有可用的通道，请编辑后再开始。");
    return m_missing ? QStringLiteral("有 %1 个通道已从平台删除，轮巡时跳过。").arg(m_missing) : QString();
}

void CruiseView::toggle()
{
    if (running()) {
        m_cruiser.pause();
    } else {
        load();
        m_cruiser.start();
    }
    m_wanted = running();
    m_settings->set("cruise/running", running());
}

QString CruiseView::save(int index, const QString &name, const QVariantList &channels)
{
    CruiseGroup g;
    g.name = name.trimmed().left(30);
    if (g.name.isEmpty())
        return QStringLiteral("请填写轮巡组名称");
    for (int i = 0; i < m_groups.size(); ++i)
        if (i != index && m_groups[i].name == g.name)
            return QStringLiteral("已经有同名的轮巡组，请换个名称");
    for (const auto &c : channels)
        g.channels.append(qint64(c.toDouble()));
    if (g.channels.isEmpty())
        return QStringLiteral("请至少选择一个通道");
    auto next = m_groups;
    const bool isNew = index < 0 || index >= next.size();
    if (isNew)
        next.append(g);
    else
        next[index] = g;
    if (!m_store.save(next))
        return QStringLiteral("保存失败，请检查磁盘空间");
    m_groups = next;
    if (isNew)
        setGroup(m_groups.size() - 1);
    load();
    return {};
}

void CruiseView::remove(int index)
{
    if (index < 0 || index >= m_groups.size())
        return;
    auto next = m_groups;
    next.removeAt(index);
    if (!m_store.save(next))
        return;
    m_groups = next;
    m_group = qBound(0, index < m_group ? m_group - 1 : m_group, qMax(0, m_groups.size() - 1));
    m_settings->set("cruise/group", m_group);
    load();
}

void CruiseView::setActive(bool on)
{
    m_active = on;
    if (!on)
        m_cruiser.stop();
    m_wall->setActive(on);
    if (on)
        refresh();
    else
        m_wall->clear();
}

void CruiseView::refresh()
{
    load();
    m_wall->refresh();
    if (m_active && m_wanted && !running())
        m_cruiser.start();
}
