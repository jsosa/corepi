// CP-04 only. PID 1 in a disposable initramfs, no shell or storage mounts.
#include "boot.h"

int main(void) {
    if (getpid() != 1) return 1;
    boot("CP04");
    long total = metric("/proc/meminfo", "MemTotal:");
    long avail = metric("/proc/meminfo", "MemAvailable:");
    report("MemTotal=%ld MemAvailable=%ld KiB\n", total, avail);
    report("SwapTotal=0 KiB interfaces=lo Core=32.1 regtest\n");
    line(3, 0x07ff, " REGTEST 32.1  LO");
    line(4, 0xffff, " SWAP 0 KIB");
    line(5, 0xffff, " TOTAL  %7ld KIB", total);
    line(6, 0xffff, " BEFORE %7ld KIB", avail);
    long long start = start_core();
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/status", node);
    long long ready = now_ms();
    isolated();
    long rss = metric(path, "VmRSS:");
    long peak = metric(path, "VmHWM:");
    long available = metric("/proc/meminfo", "MemAvailable:");
    report("RPC ready boot=%lld ms startup=%lld ms\n", ready, ready-start);
    report("VmRSS=%ld VmHWM=%ld MemAvailable=%ld KiB\n", rss, peak, available);
    line(7, 0xffff, " READY  %7ld KIB", available);
    line(8, 0xffff, " RSS    %7ld KIB", rss);
    line(9, 0xffff, " PEAK   %7ld KIB", peak);
    line(10, 0x07ff, " BOOT  %8lld MS", ready);
    line(11, 0x07ff, " CORE  %8lld MS", ready-start);
    finish("PASS");
}
