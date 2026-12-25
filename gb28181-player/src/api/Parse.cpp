#include "Parse.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace {
qint64 id(const QJsonValue &v) { return static_cast<qint64>(v.toDouble()); }

QString name(const QJsonObject &o)
{
    for (const char *key : {"displayName", "customName", "name", "gbId"}) {
        const QString s = o.value(QLatin1String(key)).toString();
        if (!s.isEmpty())
            return s;
    }
    return QStringLiteral("未命名");
}
}

bool parse::tree(const QByteArray &json, QVector<Device> *out)
{
    const auto doc = QJsonDocument::fromJson(json);
    if (!doc.isArray())
        return false;
    QVector<Device> list;
    for (const auto &node : doc.array()) {
        const auto o = node.toObject();
        const auto d = o.value("device").toObject();
        if (d.isEmpty())
            return false;
        Device dev;
        dev.id = id(d.value("id"));
        dev.name = name(d);
        dev.enabled = d.value("enabled").toBool(true);
        dev.online = dev.enabled && d.value("online").toBool();
        const QString select = d.value("streamSelect").toString();
        dev.subStream = !select.isEmpty() && select != QLatin1String("NONE");
        for (const auto &item : o.value("channels").toArray()) {
            const auto c = item.toObject();
            Channel ch;
            ch.id = id(c.value("id"));
            ch.deviceId = dev.id;
            ch.name = name(c);
            ch.online = c.value("online").toBool(true);
            if (ch.id > 0)
                dev.channels.append(ch);
        }
        list.append(dev);
    }
    *out = list;
    return true;
}

bool parse::play(const QByteArray &json, PlayInfo *out)
{
    const auto o = QJsonDocument::fromJson(json).object();
    PlayInfo p;
    p.stream = o.value("stream").toString();
    p.token = o.value("token").toString();
    p.path = o.value("wsFlv").toString();
    // 只接受平台内的相对路径，避免把连接引到别处
    if (p.stream.isEmpty() || !p.path.startsWith('/') || p.path.startsWith(QLatin1String("//")))
        return false;
    *out = p;
    return true;
}

bool parse::records(const QByteArray &json, QVector<RecordItem> *out, bool *complete)
{
    const auto o = QJsonDocument::fromJson(json).object();
    if (!o.value("items").isArray())
        return false;
    QVector<RecordItem> list;
    for (const auto &v : o.value("items").toArray()) {
        const auto i = v.toObject();
        RecordItem r{QDateTime::fromString(i.value("start").toString(), Qt::ISODate),
                     QDateTime::fromString(i.value("end").toString(), Qt::ISODate)};
        if (r.start.isValid() && r.end.isValid() && r.end > r.start)
            list.append(r);
    }
    *out = list;
    *complete = o.value("complete").toBool(true);
    return true;
}

QString parse::error(int status, const QByteArray &body)
{
    const QString m = QJsonDocument::fromJson(body).object().value("message").toString();
    if (!m.isEmpty())
        return m;
    if (status == 0)
        return QStringLiteral("连接不上服务器，请检查网络和服务器地址");
    if (status == 401)
        return QStringLiteral("登录已失效，请重新登录");
    if (status == 403)
        return QStringLiteral("当前账号没有这项权限");
    if (status == 404)
        return QStringLiteral("平台不支持这项功能，请联系管理员升级平台");
    return QStringLiteral("服务器暂时无法处理，请稍后重试（%1）").arg(status);
}
