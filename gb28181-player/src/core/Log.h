#pragma once
#include <QString>

/// 按天滚动的日志文件，保留 14 天。
namespace logfile {
void install(const QString &dir, bool verbose);
void setVerbose(bool on);
QString dir();
}
