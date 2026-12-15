#include "runtime.h"

int main(void) {
    if (getpid() != 1) return 1;
    boot("CP06");
    require(!mount("sysfs", "/sys", "sysfs", MS_RDONLY|MS_NOEXEC|MS_NOSUID|MS_NODEV, NULL),
            "FAIL sysfs");
    protect_card();
    lock_modules();
    start_core();
    audit();
    line(3,0xffff," RAM ONLY  SWAP 0");
    line(4,0xffff," MODULES 2 LOCKED");
    line(5,0xffff," SD READ ONLY");
    line(6,0xffff," SD MOUNTS 0");
    line(7,0xffff," DISK REFS 0");
    line(8,0xffff," RPC BEFORE OK");
    audit();
    idle_card();
    sleep(1);
    idle_card();
    line(1,0x07e0," REMOVE BOOT SD");
    report("CP06 REMOVE BOOT SD\n");
    long long start = now_ms();
    while (present()) {
        require(now_ms()-start < 300000, "FAIL SD timeout");
        usleep(200000);
    }
    line(1,0xffe0," KEEP SLOT EMPTY");
    line(9,0xffff," SD ABSENT");
    for (int i=1; i<=3; ++i) {
        sleep(1);
        require(!present(), "FAIL SD returned");
        audit();
        require(rpc_ready(), "FAIL RPC after");
        require(!present(), "FAIL SD returned");
        report("CP06 absent RPC %d OK\n",i);
    }
    audit();
    line(10,0xffff," RPC AFTER 3 OK");
    line(11,0x07ff," SLOT EMPTY");
    require(!present(), "FAIL SD returned");
    finish("PASS");
}
