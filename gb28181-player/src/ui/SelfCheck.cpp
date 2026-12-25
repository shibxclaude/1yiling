#include "SelfCheck.h"
#include <QDir>
#include <QFile>
#ifdef Q_OS_WIN
#include <windows.h>
#include <psapi.h>
#endif

Usage currentUsage()
{
    Usage u;
#if defined(Q_OS_WIN)
    PROCESS_MEMORY_COUNTERS_EX m{};
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&m), sizeof(m)))
        u.memoryMb = m.PrivateUsage / 1048576.0;
    DWORD n = 0;
    if (GetProcessHandleCount(GetCurrentProcess(), &n))
        u.handles = int(n);
#elif defined(Q_OS_LINUX)
    QFile f("/proc/self/status");
    if (f.open(QIODevice::ReadOnly))
        for (const QByteArray &line : f.readAll().split('\n')) {
            if (line.startsWith("VmRSS:"))
                u.memoryMb = line.mid(6).trimmed().split(' ').first().toDouble() / 1024;
            if (line.startsWith("Threads:"))
                u.threads = line.mid(8).trimmed().toInt();
        }
    u.handles = QDir("/proc/self/fd").entryList(QDir::Files | QDir::System | QDir::NoDotAndDotDot).size();
#endif
    return u;
}
