// CP-04 only. PID 1 in a disposable initramfs, no shell or storage mounts.
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <fcntl.h>
#include <net/if.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "hat.h"

static pid_t node;
static int serial = -1;
#define report(...) do { printf(__VA_ARGS__); if (serial >= 0) dprintf(serial, __VA_ARGS__); } while (0)

static void finish(const char *result) {
    if (node > 0) {
        kill(node, SIGTERM);
        for (int n = 0; n < 300; n++) {
            int status;
            if (waitpid(node, &status, WNOHANG) == node) {
                node = 0;
                if (status) result = "FAIL shutdown";
                break;
            }
            usleep(100000);
        }
        if (node > 0) {
            kill(node, SIGKILL);
            result = "FAIL shutdown timeout";
        }
    }
    if (!strcmp(result, "PASS")) {
        line(1, 0x07e0, " PASS  CORE STOPPED");
    } else {
        line(1, 0xf800, " FAILED");
        line(11, 0xffe0, "%.20s", result);
    }
    report("CP04 %s\n", result);
    for (;;) pause();
}

static long metric(const char *path, const char *label) {
    FILE *f = fopen(path, "r");
    char line[256];
    long value = -1;
    if (!f) finish("FAIL metrics");
    while (fgets(line, sizeof line, f))
        if (!strncmp(line, label, strlen(label))) {
            if (sscanf(line + strlen(label), "%ld", &value) != 1) value = -1;
            break;
        }
    fclose(f);
    if (value < 0) finish("FAIL missing metric");
    return value;
}

static void isolated(void) {
    if (metric("/proc/meminfo", "SwapTotal:")) finish("FAIL swap");
    struct if_nameindex *ifs = if_nameindex();
    if (!ifs || !ifs[0].if_index || strcmp(ifs[0].if_name, "lo") || ifs[1].if_index)
        finish("FAIL interfaces");
    if_freenameindex(ifs);
}

static long long now_ms(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_BOOTTIME, &t)) finish("FAIL clock");
    return t.tv_sec * 1000LL + t.tv_nsec / 1000000;
}

static void silence(void) {
    int fd = open("/dev/null", O_RDWR);
    if (fd < 0) _exit(126);
    for (int i = 0; i < 3; ++i) if (dup2(fd, i) < 0) _exit(126);
    close(fd);
}

// Only the CLI exit status crosses the process boundary.
static int rpc_ready(void) {
    pid_t p = fork();
    if (p < 0) finish("FAIL fork");
    if (!p) {
        silence();
        execl("/bitcoin-cli", "bitcoin-cli", "-regtest", "-datadir=/run",
              "-rpcconnect=127.0.0.1", "-rpcclienttimeout=3", "getblockchaininfo", NULL);
        _exit(127);
    }
    int status;
    return waitpid(p, &status, 0) == p && status == 0;
}

int main(void) {
    if (getpid() != 1) return 1;
    umask(077);
    setbuf(stdout, NULL);
    if (mount("proc", "/proc", "proc", 0, NULL) ||
        mount("devtmpfs", "/dev", "devtmpfs", 0, NULL) ||
        mount("tmpfs", "/run", "tmpfs", MS_NOSUID|MS_NODEV|MS_NOEXEC, "size=128M,mode=0700"))
        finish("FAIL RAM mounts");
    serial = open("/dev/ttyAMA0", O_WRONLY|O_NOCTTY|O_CLOEXEC|O_NONBLOCK);
    start_hat(" COREPI  CP04");
    struct utsname u;
    if (uname(&u)) finish("FAIL uname");
    line(2, 0xffff, " LINUX %.12s", u.release);
    report("CP04 Linux %s %s\n", u.release, u.machine);
    isolated();
    int s = socket(AF_INET, SOCK_DGRAM|SOCK_CLOEXEC, 0);
    struct ifreq req = {.ifr_name = "lo"};
    if (s < 0 || ioctl(s, SIOCGIFFLAGS, &req)) finish("FAIL lo flags");
    req.ifr_flags |= IFF_UP;
    if (ioctl(s, SIOCSIFFLAGS, &req)) finish("FAIL lo up");
    close(s);
    long total = metric("/proc/meminfo", "MemTotal:");
    long avail = metric("/proc/meminfo", "MemAvailable:");
    report("MemTotal=%ld MemAvailable=%ld KiB\n", total, avail);
    report("SwapTotal=0 KiB interfaces=lo Core=32.1 regtest\n");
    line(3, 0x07ff, " REGTEST 32.1  LO");
    line(4, 0xffff, " SWAP 0 KIB");
    line(5, 0xffff, " TOTAL  %7ld KIB", total);
    line(6, 0xffff, " BEFORE %7ld KIB", avail);
    // Pi Zero has no battery-backed RTC. Keep the fresh regtest chain
    // later than genesis without requiring a network time source.
    struct timespec floor_time = {.tv_sec = 1767225600};
    if (time(NULL) < floor_time.tv_sec) {
        if (clock_settime(CLOCK_REALTIME, &floor_time)) finish("FAIL clock floor");
        report("Test clock floor applied (2026-01-01 UTC)\n");
    }
    long long start = now_ms();
    node = fork();
    if (node < 0) finish("FAIL fork");
    if (!node) {
        silence();
        execl("/bitcoind", "bitcoind", "-regtest", "-datadir=/run", "-disablewallet",
              "-server=1", "-rpcbind=127.0.0.1", "-rpcallowip=127.0.0.1",
              "-networkactive=0", "-listen=0", "-dnsseed=0", "-discover=0",
              "-maxconnections=0", "-dbcache=16", "-maxmempool=5", "-par=1",
              "-rpcthreads=2", "-persistmempool=0", "-debuglogfile=0",
              "-printtoconsole=0", "-nosettings", NULL);
        _exit(127);
    }
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/status", node);
    while (!rpc_ready()) {
        int status;
        if (waitpid(node, &status, WNOHANG) == node) {
            report("Core wait status=%d\n", status);
            node = 0;
            finish("FAIL Core exited");
        }
        if (now_ms() - start > 180000) finish("FAIL RPC timeout");
        usleep(250000);
    }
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
