#pragma once
/// 本进程占用的内存（MB）和句柄数，用于长时间运行时排查泄漏。取不到时为 -1。
struct Usage {
    double memoryMb = -1;
    int handles = -1;
    int threads = -1;
};
Usage currentUsage();
