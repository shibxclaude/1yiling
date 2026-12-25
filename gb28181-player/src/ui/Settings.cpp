#include "Settings.h"
#include "core/Log.h"
#include <QDir>
#include <QFile>
#include <QStandardPaths>

Settings::Settings(const QString &dir, QObject *parent) : QObject(parent), m_dir(dir), m_store(dir + "/settings.ini", QSettings::IniFormat)
{
    m_store.setIniCodec("UTF-8");
}

void Settings::set(const QString &key, const QVariant &value)
{
    if (m_store.value(key) == value)
        return;
    if (value.isValid())
        m_store.setValue(key, value);
    else
        m_store.remove(key);
    m_store.sync();
    QFile::setPermissions(m_store.fileName(), QFile::ReadOwner | QFile::WriteOwner); // 里面可能有登录令牌
    emit changed();
}

void Settings::setVerbose(bool v)
{
    set("verbose", v);
    logfile::setVerbose(v);
}

QString Settings::pictures() const
{
    const QString saved = get("pictures").toString();
    return saved.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + QStringLiteral("/视频播放器") : saved;
}
