#include "Log.h"
#include <QDate>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QRegularExpression>
#include <atomic>
#include <cstdio>

namespace {
constexpr int KeepDays = 14;
QMutex mutex;
QFile file;
QDate day;
QString folder;
std::atomic<bool> verboseOn{false};

void rotate(const QDate &today)
{
    file.close();
    file.setFileName(folder + "/" + today.toString("yyyy-MM-dd") + ".log");
    file.open(QIODevice::Append | QIODevice::Text);
    day = today;
    for (const QString &f : QDir(folder).entryList({"*.log"}, QDir::Files)) {
        const QDate d = QDate::fromString(f.left(10), "yyyy-MM-dd");
        if (d.isValid() && d.daysTo(today) >= KeepDays)
            QFile::remove(folder + "/" + f);
    }
}

void write(QtMsgType type, const QMessageLogContext &, const QString &text)
{
    if (type == QtDebugMsg && !verboseOn)
        return;
    static const QRegularExpression secret("(token=|Bearer\\s+)[^\\s&\"]+");
    QString safe = text;
    safe.replace(secret, "\\1***");
    const char *level = type == QtDebugMsg ? "调试" : type == QtInfoMsg ? "信息" : type == QtWarningMsg ? "警告" : "错误";
    const auto now = QDateTime::currentDateTime();
    const QByteArray line = (now.toString("HH:mm:ss.zzz ") + QString::fromUtf8(level) + " " + safe + "\n").toUtf8();
    QMutexLocker lock(&mutex);
    if (day != now.date())
        rotate(now.date());
    file.write(line);
    file.flush();
    fputs(line.constData(), stderr);
}
}

void logfile::install(const QString &dir, bool verbose)
{
    folder = dir;
    verboseOn = verbose;
    QDir().mkpath(dir);
    qInstallMessageHandler(write);
}

void logfile::setVerbose(bool on) { verboseOn = on; }
QString logfile::dir() { return folder; }
