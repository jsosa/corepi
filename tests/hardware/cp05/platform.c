// Single-purpose PID 1 for the disposable CP-05 signing test.
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <fcntl.h>
#include <net/if.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "../cp04/hat.h"

extern int benchmark(const char *binary, const char *root);

void display(int row, const char *text) {
    line(row, row==1 ? 0xffe0 : (row==3 || row==7 ? 0x07ff : 0xffff), "%s", text);
}

long sample(const char *path, const char *key) {
    FILE *fp=fopen(path, "r");
    if (!fp) return -1;
    char buf[256];
    long value=-1;
    while (fgets(buf, sizeof buf, fp)) {
        if (strncmp(buf,key,strlen(key))==0) {
            if (sscanf(buf+strlen(key),"%ld",&value)!=1) value=-1;
            break;
        }
    }
    fclose(fp);
    return value;
}

int isolation_ok(void) {
    if (sample("/proc/meminfo","SwapTotal:")!=0) return 0;
    struct if_nameindex *interfaces=if_nameindex();
    if (!interfaces) return 0;
    int ok=interfaces[0].if_index && !strcmp(interfaces[0].if_name,"lo") && !interfaces[1].if_index;
    if_freenameindex(interfaces);
    return ok;
}

static void halt_probe(int failed) {
    line(1, failed ? 0xf800 : 0x07e0, failed ? " FAILED" : " PASS  VERIFIED");
    puts(failed ? "CP05 FAIL" : "CP05 PASS");
    for (;;) pause();
}

int main(void) {
    if (getpid()!=1) return 1;
    setbuf(stdout,NULL);
    umask(077);
    struct rlimit none={0,0};
    if (setrlimit(RLIMIT_CORE,&none) ||
        mount("proc","/proc","proc",0,NULL) ||
        mount("devtmpfs","/dev","devtmpfs",0,NULL) ||
        mount("tmpfs","/run","tmpfs",MS_NOSUID|MS_NODEV|MS_NOEXEC,"size=160M,mode=0700"))
        halt_probe(1);
    start_hat(" COREPI  CP05");
    if (!isolation_ok()) halt_probe(1);
    int fd=socket(AF_INET,SOCK_DGRAM|SOCK_CLOEXEC,0);
    struct ifreq req={.ifr_name="lo"};
    if (fd<0 || ioctl(fd,SIOCGIFFLAGS,&req)) halt_probe(1);
    req.ifr_flags|=IFF_UP;
    if (ioctl(fd,SIOCSIFFLAGS,&req)) halt_probe(1);
    close(fd);
    struct timespec floor_time={.tv_sec=1767225600};
    if (time(NULL)<floor_time.tv_sec && clock_settime(CLOCK_REALTIME,&floor_time)) halt_probe(1);
    int failed=benchmark("/bitcoind","/run");
    if (umount("/run")) {
        display(11," TMPFS BUSY");
        failed=1;
    }
    halt_probe(failed);
}
