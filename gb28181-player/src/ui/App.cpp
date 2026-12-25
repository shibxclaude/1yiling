#include "App.h"
#include "SelfCheck.h"
#include "core/Log.h"
#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QRegularExpression>
#ifdef Q_OS_ANDROID
#include <QAndroidJniEnvironment>
#include <QtAndroid>

/// 把图片放进系统相册；普通应用目录里的图片用户找不到。
static bool toGallery(const QString &file, const QString &name)
{
    if (QtAndroid::androidSdkVersion() < 29) {
        const QString permission = "android.permission.WRITE_EXTERNAL_STORAGE";
        if (QtAndroid::requestPermissionsSync({permission}).value(permission) != QtAndroid::PermissionResult::Granted)
            return false;
    }
    const auto resolver = QtAndroid::androidContext().callObjectMethod("getContentResolver", "()Landroid/content/ContentResolver;");
    const auto uri = QAndroidJniObject::callStaticObjectMethod(
        "android/provider/MediaStore$Images$Media", "insertImage",
        "(Landroid/content/ContentResolver;Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;", resolver.object(),
        QAndroidJniObject::fromString(file).object(), QAndroidJniObject::fromString(name).object(), nullptr);
    QAndroidJniEnvironment env;
    if (env->ExceptionCheck()) {
        env->ExceptionClear();
        return false;
    }
    return uri.isValid();
}
#endif

App::App(const QString &dir, const QString &home, QObject *parent)
    : QObject(parent), m_settings(new Settings(dir, this)), m_live(new Wall(&m_api, m_settings, &m_directory, this)),
      m_cruise(new CruiseView(&m_api, m_settings, &m_directory, this)), m_playback(new PlaybackView(&m_api, &m_directory, this)),
      m_ptz(new Ptz(&m_api, this)), m_audio(new AudioOut(this)), m_home(home)
{
    QVector<qint64> slots_;
    for (const QString &s : m_settings->get("live/slots").toString().split(','))
        slots_.append(s.toLongLong());
    m_live->restore(slots_, m_settings->get("live/size", 4).toInt());

    connect(&m_api, &ApiClient::untrusted, this, [this](const QByteArray &fp, bool changed) {
        if (m_pending == fp)
            return;
        qWarning("服务器证书%s，等待确认", changed ? "发生变化" : "尚未信任");
        if (m_loggedIn)
            leave(QStringLiteral("服务器证书发生变化，请重新登录并核对"));
        if (!m_loggingIn)
            return;
        m_pending = fp;
        m_certificateChanged = changed;
        m_loggingIn = false;
        emit loginChanged();
    });
    connect(&m_api, &ApiClient::loggedOut, this, &App::leave);
    connect(&m_events, &EventSocket::devicesChanged, &m_reload, QOverload<>::of(&QTimer::start));
    connect(&m_events, &EventSocket::liveChanged, this, &App::connectedChanged);
    connect(&m_events, &EventSocket::playbackFinished, m_playback, &PlaybackView::finished);
    // 推送因登录失效被拒时，用一次普通请求触发重新登录，之后换上新令牌
    connect(&m_events, &EventSocket::unauthorized, this, [this] {
        m_events.close();
        loadDevices();
    });
    connect(m_ptz, &Ptz::failed, this, &App::notice);
    connect(m_playback, &PlaybackView::failed, this, &App::notice);
    connect(m_live, &Wall::changed, this, [this] {
        m_ptz->release(); // 换了画面还继续转动会转错摄像机
        updateAudio();
        saveLive();
    });
    connect(m_settings, &Settings::changed, this, [this] { m_live->refresh(); });

    m_reload.setSingleShot(true);
    m_reload.setInterval(300);
    connect(&m_reload, &QTimer::timeout, this, &App::loadDevices);
    m_poll.setInterval(30000);
    connect(&m_poll, &QTimer::timeout, this, [this] {
        if (!m_events.live())
            loadDevices();
    });
    m_check.setInterval(60000);
    connect(&m_check, &QTimer::timeout, this, [this] {
        const Usage u = currentUsage();
        qInfo("运行状况：内存 %.1f MB，句柄 %d，线程 %d，预览 %d 路，轮巡 %d 路", u.memoryMb, u.handles, u.threads, m_live->playing(),
              m_cruise->screen()->playing());
    });
    m_check.start();

    const QString token = m_settings->get("token").toString();
    const QUrl base = ApiClient::parseServer(server());
    if (!token.isEmpty() && base.isValid()) {
        m_api.setServer(base, {QByteArray::fromHex(m_settings->get("pin").toByteArray())});
        m_api.resume(token, user(), m_settings->get("role").toString());
        enter();
    }
}

App::~App()
{
    m_ptz->release();
    m_audio->setSource(nullptr);
}

void App::login(const QString &server, const QString &user, const QString &password, bool keep)
{
    const QUrl base = ApiClient::parseServer(server);
    m_loginError.clear();
    m_pending.clear();
    if (!base.isValid())
        m_loginError = QStringLiteral("服务器地址不正确，例如 192.168.1.10");
    else if (user.trimmed().isEmpty() || password.isEmpty())
        m_loginError = QStringLiteral("请填写用户名和密码");
    if (!m_loginError.isEmpty()) {
        emit loginChanged();
        return;
    }
    // 指纹只对保存它的那台服务器有效
    const QString address = base.toString().mid(8);
    if (address != this->server())
        m_settings->set("pin", {});
    m_settings->set("server", address);
    m_settings->set("user", user.trimmed());
    m_api.setServer(base, {QByteArray::fromHex(m_settings->get("pin").toByteArray())});
    m_loginUser = user.trimmed();
    m_loginPassword = password;
    m_loginKeep = keep;
    doLogin();
}

void App::doLogin()
{
    m_loggingIn = true;
    emit loginChanged();
    m_api.login(m_loginUser, m_loginPassword, [this](const QString &error) {
        m_loggingIn = false;
        m_loginPassword.clear();
        m_loginError = error;
        if (error.isEmpty()) {
            m_settings->set("token", m_loginKeep ? QVariant(m_api.token()) : QVariant());
            m_settings->set("role", m_loginKeep ? QVariant(m_api.role()) : QVariant());
            enter();
        }
        emit loginChanged();
    });
}

void App::answerCertificate(bool accept)
{
    if (m_pending.isEmpty())
        return;
    const QByteArray pin = m_pending;
    m_pending.clear();
    if (!accept) {
        m_loginPassword.clear();
        emit loginChanged();
        return;
    }
    m_settings->set("pin", QString::fromLatin1(pin.toHex()));
    m_api.setServer(m_api.server(), {pin});
    doLogin();
}

void App::enter()
{
    qInfo("已登录，角色 %s", qUtf8Printable(m_api.role()));
    m_loggedIn = true;
    m_events.open(m_api.server(), m_api.trust(), m_api.token());
    m_poll.start();
    const bool cruise = m_home == "live" && m_settings->autoCruise() && m_settings->get("cruise/running", false).toBool();
    loadDevices();
    emit loginChanged();
    setPage(cruise ? "cruise" : m_home);
    if (cruise)
        m_cruise->resume();
}

void App::leave(const QString &reason)
{
    if (!m_loggedIn)
        return;
    qInfo("退出登录：%s", qUtf8Printable(reason));
    m_ptz->release();
    setPage("login");
    m_loggedIn = false;
    m_loaded = false;
    m_events.close();
    m_poll.stop();
    m_reload.stop();
    m_settings->set("token", {});
    m_settings->set("role", {});
    m_devices.clear();
    m_online = 0;
    m_loginError = reason;
    emit devicesChanged();
    emit loginChanged();
}

void App::logout()
{
    leave({});
    m_api.logout();
    emit loginChanged();
}

void App::setPage(const QString &page)
{
    if (page == m_page)
        return;
    m_page = page;
    m_ptz->release();
    activate();
    emit pageChanged();
}

void App::activate()
{
    // 只有当前页面拉流；设置页不打断正在看的内容
    const bool on = m_loggedIn && m_foreground;
    if (m_page != "settings" || !on) {
        m_live->setActive(on && m_page == "live");
        if (!(on && m_page == "cruiseEdit"))
            m_cruise->setActive(on && m_page == "cruise");
        m_playback->setActive(on && m_page == "playback");
    }
    updateAudio();
}

void App::setForeground(bool on)
{
    if (on == m_foreground)
        return;
    m_foreground = on;
    m_ptz->release();
    activate();
}

void App::setMuted(bool on)
{
    if (on == m_muted)
        return;
    m_muted = on;
    updateAudio();
    emit mutedChanged();
}

void App::updateAudio()
{
    Session *s = nullptr;
    if (!m_muted && m_foreground)
        s = m_page == "playback" ? m_playback->window()->session() : m_page == "live" ? m_live->tile(m_live->selected())->session() : nullptr;
    m_audio->setSource(s);
}

void App::saveLive()
{
    QStringList list;
    for (qint64 c : m_live->channels())
        list.append(QString::number(c));
    m_settings->set("live/slots", list.join(','));
    m_settings->set("live/size", m_live->size());
}

void App::loadDevices()
{
    m_api.tree([this](const QVector<Device> &list, const QString &error) {
        if (!m_loggedIn)
            return;
        m_devicesError = error;
        if (!error.isEmpty()) { // 保留原来的列表，正在播放的不受影响
            emit devicesChanged();
            return;
        }
        // 重新登录后换了令牌
        if (!m_events.live())
            m_events.open(m_api.server(), m_api.trust(), m_api.token());
        if (m_settings->get("token").isValid())
            m_settings->set("token", m_api.token());
        QHash<qint64, Directory::Entry> channels;
        QVariantList devices;
        m_online = 0;
        for (const Device &d : list) {
            m_online += d.online;
            QVariantList items;
            for (const Channel &c : d.channels) {
                channels.insert(c.id, {c.name, d.name, d.online, d.subStream});
                items.append(QVariantMap{{"id", double(c.id)}, {"name", c.name}, {"online", d.online}});
            }
            devices.append(QVariantMap{{"id", double(d.id)}, {"name", d.name}, {"online", d.online}, {"channels", items}});
        }
        m_directory.channels = channels;
        m_loaded = true;
        if (devices != m_devices)
            m_devices = devices;
        emit devicesChanged();
        m_live->refresh();
        m_cruise->refresh();
    });
}

void App::refreshDevices()
{
    if (m_api.canControl())
        for (const auto &d : m_devices)
            if (d.toMap().value("online").toBool())
                m_api.sync(qint64(d.toMap().value("id").toDouble()), [](const QString &) {});
    loadDevices();
}

void App::snapshot(QObject *object)
{
    auto *tile = qobject_cast<Tile *>(object);
    const QImage image = tile && tile->playing() ? tile->session()->frames()->image() : QImage();
    if (image.isNull()) {
        emit notice(QStringLiteral("这个画面还没有视频，无法抓图"));
        return;
    }
    QString name = tile->name();
    name.replace(QRegularExpression("[\\\\/:*?\"<>|\\x00-\\x1f]"), "_");
    const QString dir = m_settings->pictures();
    const QString file = dir + "/" + name + QDateTime::currentDateTime().toString("_yyyyMMdd_HHmmss_zzz") + ".png";
#ifdef Q_OS_ANDROID
    const QString temp = QDir::tempPath() + "/snapshot.png";
    emit notice(image.save(temp) && toGallery(temp, name) ? QStringLiteral("已保存到相册") : QStringLiteral("抓图保存失败，请检查相册权限"));
    QFile::remove(temp);
    return;
#endif
    if (QDir().mkpath(dir) && image.save(file))
        emit notice(QStringLiteral("已保存到 %1").arg(QDir::toNativeSeparators(file)));
    else
        emit notice(QStringLiteral("抓图保存失败，请在设置中更改保存位置"));
}

void App::setLandscape(bool on)
{
#ifdef Q_OS_ANDROID
    constexpr int SensorLandscape = 6, Portrait = 1, KeepScreenOn = 128;
    QtAndroid::runOnAndroidThread([on] {
        auto activity = QtAndroid::androidActivity();
        activity.callMethod<void>("setRequestedOrientation", "(I)V", on ? SensorLandscape : Portrait);
        activity.callObjectMethod("getWindow", "()Landroid/view/Window;").callMethod<void>(on ? "addFlags" : "clearFlags", "(I)V", KeepScreenOn);
    });
#else
    Q_UNUSED(on)
#endif
}

void App::openFolder(const QString &path)
{
    QDir().mkpath(path);
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

QString App::logDir() const { return logfile::dir(); }
