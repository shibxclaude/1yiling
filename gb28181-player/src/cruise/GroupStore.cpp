#include "GroupStore.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

GroupStore::GroupStore(QString file) : m_file(std::move(file)) {}

QVector<CruiseGroup> GroupStore::load() const
{
    QFile f(m_file);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    QVector<CruiseGroup> out;
    for (const auto &v : QJsonDocument::fromJson(f.readAll()).array()) {
        const auto o = v.toObject();
        CruiseGroup g;
        g.name = o.value("name").toString();
        for (const auto &c : o.value("channels").toArray())
            g.channels.append(qint64(c.toDouble()));
        if (!g.name.isEmpty())
            out.append(g);
    }
    return out;
}

bool GroupStore::save(const QVector<CruiseGroup> &groups) const
{
    QJsonArray list;
    for (const auto &g : groups) {
        QJsonArray channels;
        for (qint64 c : g.channels)
            channels.append(double(c));
        list.append(QJsonObject{{"name", g.name}, {"channels", channels}});
    }
    QDir().mkpath(QFileInfo(m_file).path());
    QSaveFile f(m_file); // 写完再替换，中途断电不会损坏原文件
    return f.open(QIODevice::WriteOnly) && f.write(QJsonDocument(list).toJson()) >= 0 && f.commit();
}
