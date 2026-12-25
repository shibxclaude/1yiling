#pragma once
#include "AudioOut.h"
#include "CruiseView.h"
#include "PlaybackView.h"
#include "Ptz.h"
#include "Settings.h"
#include "Wall.h"
#include "api/EventSocket.h"

/// 界面的总入口：登录、设备列表和各页面的协调。
class App : public QObject {
    Q_OBJECT
    Q_PROPERTY(QObject *live READ live CONSTANT)
    Q_PROPERTY(QObject *cruise READ cruise CONSTANT)
    Q_PROPERTY(QObject *playback READ playback CONSTANT)
    Q_PROPERTY(QObject *ptz READ ptz CONSTANT)
    Q_PROPERTY(QObject *settings READ settings CONSTANT)
    Q_PROPERTY(QString page READ page WRITE setPage NOTIFY pageChanged)
    Q_PROPERTY(bool loggedIn READ loggedIn NOTIFY loginChanged)
    Q_PROPERTY(bool loggingIn READ loggingIn NOTIFY loginChanged)
    Q_PROPERTY(QString loginError READ loginError NOTIFY loginChanged)
    Q_PROPERTY(QString fingerprint READ fingerprint NOTIFY loginChanged) ///< 非空表示等待确认证书
    Q_PROPERTY(bool certificateChanged READ certificateChanged NOTIFY loginChanged)
    Q_PROPERTY(QString server READ server NOTIFY loginChanged)
    Q_PROPERTY(QString user READ user NOTIFY loginChanged)
    Q_PROPERTY(bool canControl READ canControl NOTIFY loginChanged)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY devicesChanged)
    Q_PROPERTY(int onlineCount READ onlineCount NOTIFY devicesChanged)
    Q_PROPERTY(bool devicesLoaded READ devicesLoaded NOTIFY devicesChanged)
    Q_PROPERTY(QString devicesError READ devicesError NOTIFY devicesChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY mutedChanged)
public:
    App(const QString &dir, const QString &home, QObject *parent = nullptr);
    ~App() override;

    QObject *live() const { return m_live; }
    QObject *cruise() const { return m_cruise; }
    QObject *playback() const { return m_playback; }
    QObject *ptz() const { return m_ptz; }
    QObject *settings() const { return m_settings; }
    QString page() const { return m_page; }
    void setPage(const QString &page);
    bool loggedIn() const { return m_loggedIn; }
    bool loggingIn() const { return m_loggingIn; }
    QString loginError() const { return m_loginError; }
    QString fingerprint() const { return m_pending.isEmpty() ? QString() : Trust::display(m_pending); }
    bool certificateChanged() const { return m_certificateChanged; }
    QString server() const { return m_settings->get("server").toString(); }
    QString user() const { return m_settings->get("user").toString(); }
    bool canControl() const { return m_api.canControl(); }
    QVariantList devices() const { return m_devices; }
    int onlineCount() const { return m_online; }
    bool devicesLoaded() const { return m_loaded; }
    QString devicesError() const { return m_devicesError; }
    bool connected() const { return m_events.live(); }
    bool muted() const { return m_muted; }
    void setMuted(bool on);

    Q_INVOKABLE void login(const QString &server, const QString &user, const QString &password, bool keep);
    Q_INVOKABLE void answerCertificate(bool accept);
    Q_INVOKABLE void logout();
    Q_INVOKABLE void refreshDevices(); ///< 让在线设备重新上报通道，再读取列表
    Q_INVOKABLE void snapshot(QObject *tile);
    Q_INVOKABLE void openFolder(const QString &path);
    Q_INVOKABLE QString logDir() const;
    Q_INVOKABLE QString toLocal(const QUrl &url) const { return url.toLocalFile(); }
    Q_INVOKABLE void setLandscape(bool on); ///< 手机全屏时横过来，并保持屏幕常亮
    void setForeground(bool on); ///< 手机切到后台时停止拉流

signals:
    void pageChanged();
    void loginChanged();
    void devicesChanged();
    void connectedChanged();
    void mutedChanged();
    void notice(const QString &text);

private:
    void enter();
    void leave(const QString &reason);
    void loadDevices();
    void activate();
    void updateAudio();
    void saveLive();
    void doLogin();

    Settings *m_settings;
    ApiClient m_api;
    EventSocket m_events;
    Directory m_directory;
    Wall *m_live;
    CruiseView *m_cruise;
    PlaybackView *m_playback;
    Ptz *m_ptz;
    AudioOut *m_audio;
    QString m_home; ///< 登录后先打开的页面
    QString m_page = "login";
    QVariantList m_devices;
    QString m_devicesError;
    QString m_loginError;
    QByteArray m_pending;
    QString m_loginUser, m_loginPassword;
    bool m_loginKeep = false;
    int m_online = 0;
    bool m_loggedIn = false, m_loggingIn = false, m_certificateChanged = false, m_loaded = false, m_muted = true, m_foreground = true;
    QTimer m_reload, m_poll, m_check;
};
