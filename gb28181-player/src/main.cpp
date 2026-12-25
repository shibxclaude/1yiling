#include "core/Log.h"
#include "ui/App.h"
#include "ui/VideoItem.h"
#include <QApplication>
#include <QCommandLineParser>
#include <QDir>
#include <QLockFile>
#include <QLoggingCategory>
#include <QMenu>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QSystemTrayIcon>

int main(int argc, char **argv)
{
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
    QQuickWindow::setDefaultAlphaBuffer(false);
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("gbplayer");
    QCoreApplication::setApplicationVersion(APP_VERSION);
    QGuiApplication::setApplicationDisplayName(QStringLiteral("视频播放器"));
    QApplication::setWindowIcon(QIcon(":/icon.png"));
#ifdef Q_OS_WIN
    QApplication::setFont(QFont("Microsoft YaHei UI"));
#endif

    QCommandLineParser cli;
    cli.addHelpOption();
    cli.addVersionOption();
    cli.addOption({"mobile", QStringLiteral("使用手机界面")});
    cli.addOption({"data", QStringLiteral("设置和日志所在的文件夹"), "dir"});
    cli.process(app);

    const QString dir = cli.isSet("data") ? QDir(cli.value("data")).absolutePath()
                                          : QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    QDir().mkpath(dir);
    // 两个实例会互相覆盖设置
    QLockFile lock(dir + "/lock");
    if (!lock.tryLock(100)) {
        fputs("视频播放器已经在运行\n", stderr);
        return 1;
    }

    logfile::install(dir + "/logs", Settings(dir).verbose());
#ifdef Q_OS_ANDROID
    const bool mobile = true;
#else
    const bool mobile = cli.isSet("mobile");
#endif
    App controller(dir, mobile ? "devices" : "live");
    qInfo("启动 %s，Qt %s", APP_VERSION, qVersion());

    QQuickStyle::setStyle("Default");
    qmlRegisterType<VideoItem>("GbPlayer", 1, 0, "VideoItem");
    QLoggingCategory::setFilterRules("qt.qml.connections.warning=false"); // 兼容 5.12 的写法在 5.15 上会提示已过时
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("app", &controller);
    const bool tray = !mobile && QSystemTrayIcon::isSystemTrayAvailable();
    engine.rootContext()->setContextProperty("hasTray", tray);
    engine.load(QUrl(mobile ? "qrc:/mobile/Main.qml" : "qrc:/desktop/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;
    auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());

    QSystemTrayIcon icon(QIcon(":/icon.png"));
    QMenu menu;
    if (tray) {
        const auto show = [window] {
            window->show();
            window->raise();
            window->requestActivate();
        };
        menu.addAction(QStringLiteral("打开视频播放器"), show);
        menu.addAction(QStringLiteral("退出"), &app, &QCoreApplication::quit);
        icon.setContextMenu(&menu);
        icon.setToolTip(QStringLiteral("视频播放器"));
        QObject::connect(&icon, &QSystemTrayIcon::activated, window, [show](QSystemTrayIcon::ActivationReason r) {
            if (r == QSystemTrayIcon::Trigger || r == QSystemTrayIcon::DoubleClick)
                show();
        });
        icon.show();
    }
    QApplication::setQuitOnLastWindowClosed(!tray);

    QObject::connect(&app, &QGuiApplication::applicationStateChanged, &controller, [&](Qt::ApplicationState s) {
        if (mobile && s == Qt::ApplicationSuspended)
            controller.setForeground(false);
        else if (s == Qt::ApplicationActive)
            controller.setForeground(true);
        else
            static_cast<Ptz *>(controller.ptz())->release(); // 失去焦点收不到松开按键
    });
    return app.exec();
}
