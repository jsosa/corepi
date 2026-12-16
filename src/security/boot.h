// Common PID 1 support for the wallet-disabled boot probes.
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

#include "../hardware/hat.h"

static pid_t node;
static int serial = -1;
#define report(...) do { printf(__VA_ARGS__); if (serial >= 0) dprintf(serial, __VA_ARGS__); } while (0)

static const char *probe_id;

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
#ifdef CP09
        if (!strcmp(result,"CANCELLED") || !strcmp(result,"TIMED OUT") ||
            !strcmp(result,"WRONG CODE  LIMIT")) {
            line(1, 0xffe0, " SESSION STOPPED");
            line(11, 0xffe0, " %s", result);
            report("%s %s\n",probe_id,result);
            for (;;) pause();
        }
#endif
        line(1, 0xf800, " FAILED");
        line(11, 0xffe0, "%.20s", result);
    }
    report("%s %s\n", probe_id, result);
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

static void boot(const char *id) {
    probe_id = id;
    umask(077);
    setbuf(stdout, NULL);
    if (mount("proc", "/proc", "proc", 0, NULL) ||
        mount("devtmpfs", "/dev", "devtmpfs", 0, NULL) ||
        mount("tmpfs", "/run", "tmpfs", MS_NOSUID|MS_NODEV|MS_NOEXEC, "size=128M,mode=0700"))
        finish("FAIL RAM mounts");
    serial = open("/dev/ttyAMA0", O_WRONLY|O_NOCTTY|O_CLOEXEC|O_NONBLOCK);
    char title[20];
    snprintf(title, sizeof title, " COREPI  %s", id);
    start_hat(title);
    struct utsname u;
    if (uname(&u)) finish("FAIL uname");
    line(2, 0xffff, " LINUX %.12s", u.release);
    report("%s Linux %s %s\n", id, u.release, u.machine);
    isolated();
    int s = socket(AF_INET, SOCK_DGRAM|SOCK_CLOEXEC, 0);
    struct ifreq req = {.ifr_name = "lo"};
    if (s < 0 || ioctl(s, SIOCGIFFLAGS, &req)) finish("FAIL lo flags");
    req.ifr_flags |= IFF_UP;
    if (ioctl(s, SIOCSIFFLAGS, &req)) finish("FAIL lo up");
    close(s);
}

static long long start_core(void) {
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
        execl("/bitcoind", "bitcoind", "-regtest", "-datadir=/run",
#ifdef CP08_REGTEST
              "-walletbroadcast=0", "-keypool=20",
#else
              "-disablewallet",
#endif
              "-server=1", "-rpcbind=127.0.0.1", "-rpcallowip=127.0.0.1",
              "-networkactive=0", "-listen=0", "-dnsseed=0", "-discover=0",
              "-maxconnections=0", "-dbcache=16", "-maxmempool=5", "-par=1",
              "-rpcthreads=2", "-persistmempool=0", "-debuglogfile=0",
              "-printtoconsole=0", "-nosettings", NULL);
        _exit(127);
    }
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
    return start;
}
