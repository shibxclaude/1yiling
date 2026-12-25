#pragma once
#include <QObject>
#include <QSettings>
#include <QVariant>

/// 保存在本机的设置。不保存密码；勾选“保持登录”时只保存登录令牌。
class Settings : public QObject {
    Q_OBJECT
    Q_PROPERTY(int quality READ quality WRITE setQuality NOTIFY changed)       ///< 0 流畅 1 高清
    Q_PROPERTY(bool showStats READ showStats WRITE setShowStats NOTIFY changed)
    Q_PROPERTY(bool fill READ fill WRITE setFill NOTIFY changed)
    Q_PROPERTY(int stagger READ stagger WRITE setStagger NOTIFY changed)
    Q_PROPERTY(bool autoCruise READ autoCruise WRITE setAutoCruise NOTIFY changed)
    Q_PROPERTY(bool closeToTray READ closeToTray WRITE setCloseToTray NOTIFY changed)
    Q_PROPERTY(bool verbose READ verbose WRITE setVerbose NOTIFY changed)
    Q_PROPERTY(QString pictures READ pictures WRITE setPictures NOTIFY changed)
public:
    explicit Settings(const QString &dir, QObject *parent = nullptr);
    QString dir() const { return m_dir; }

    QVariant get(const QString &key, const QVariant &fallback = {}) const { return m_store.value(key, fallback); }
    void set(const QString &key, const QVariant &value);

    int quality() const { return get("quality", 0).toInt(); }
    void setQuality(int v) { set("quality", v); }
    bool showStats() const { return get("showStats", true).toBool(); }
    void setShowStats(bool v) { set("showStats", v); }
    bool fill() const { return get("fill", false).toBool(); }
    void setFill(bool v) { set("fill", v); }
    int stagger() const { return get("stagger", 100).toInt(); }
    void setStagger(int v) { set("stagger", v); }
    bool autoCruise() const { return get("autoCruise", false).toBool(); }
    void setAutoCruise(bool v) { set("autoCruise", v); }
    bool closeToTray() const { return get("closeToTray", true).toBool(); }
    void setCloseToTray(bool v) { set("closeToTray", v); }
    bool verbose() const { return get("verbose", false).toBool(); }
    void setVerbose(bool v);
    QString pictures() const;
    void setPictures(const QString &v) { set("pictures", v); }

signals:
    void changed();

private:
    QString m_dir;
    QSettings m_store;
};
