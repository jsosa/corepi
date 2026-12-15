// CP-06. Never mount the boot medium. Test only the first removal.
#include "../cp04/boot.h"
#include <dirent.h>
#include <errno.h>
#include <linux/fs.h>
#include <linux/magic.h>
#include <sys/statfs.h>
#include <sys/syscall.h>
#include <sys/sysmacros.h>

#define DISK "/sys/class/block/mmcblk0"

static void require(int ok, const char *message) {
    if (!ok) finish(message);
}

static void load_module(const char *path) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    require(fd >= 0 && syscall(SYS_finit_module, fd, "", 0) == 0, "FAIL load module");
    close(fd);
}

static void lock_modules(void) {
    load_module("/lib/nls_iso8859-1.ko");
    load_module("/lib/nls_utf8.ko");
    int fd = open("/proc/sys/kernel/modules_disabled", O_WRONLY | O_CLOEXEC);
    require(fd >= 0 && write(fd, "1", 1) == 1, "FAIL module lock");
    close(fd);
}

static void audit_modules(void) {
    require(metric("/proc/sys/kernel/modules_disabled", "") == 1, "FAIL module lock");
    FILE *fp = fopen("/proc/modules", "r");
    require(fp != NULL, "FAIL modules");
    char buf[512];
    int count = 0;
    while (fgets(buf, sizeof buf, fp)) {
        if (!strncmp(buf, "nls_iso8859_1 ", 14)) count |= 1;
        else if (!strncmp(buf, "nls_utf8 ", 9)) count |= 2;
        else finish("FAIL extra module");
    }
    require(!ferror(fp) && count == 3, "FAIL module set");
    fclose(fp);
}

static void audit_mounts(void) {
    struct statfs fs;
    require(!statfs("/", &fs) && ((unsigned int)fs.f_type == RAMFS_MAGIC || fs.f_type == TMPFS_MAGIC),
            "FAIL root type");
    require(!statfs("/run", &fs) && fs.f_type == TMPFS_MAGIC, "FAIL data type");
    FILE *fp = fopen("/proc/self/mounts", "r");
    require(fp != NULL, "FAIL mounts");
    char buf[1024], path[128], type[64];
    int found = 0;
    while (fgets(buf, sizeof buf, fp)) {
        require(strchr(buf, '\n') && sscanf(buf, "%*s %127s %63s", path, type) == 2, "FAIL mount parse");
        if (!strcmp(path, "/") && (!strcmp(type,"rootfs") || !strcmp(type,"tmpfs") ||
                                   !strcmp(type,"ramfs"))) continue;
        if (!strcmp(path, "/run") && !strcmp(type, "tmpfs")) found |= 1;
        else if (!strcmp(path, "/proc") && !strcmp(type, "proc")) found |= 2;
        else if (!strcmp(path, "/sys") && !strcmp(type, "sysfs")) found |= 4;
        else if (!strcmp(path, "/dev") && !strcmp(type, "devtmpfs")) found |= 8;
        else finish("FAIL extra mount");
    }
    require(!ferror(fp) && found == 15, "FAIL mounts");
    fclose(fp);
}

static void check_ref(int dir, const char *name) {
    struct stat st;
    require(fstatat(dir, name, &st, 0) == 0, "FAIL ref stat");
    require(!S_ISBLK(st.st_mode) && major(st.st_dev) == 0, "FAIL disk ref");
}

// At each checkpoint all CLI processes have exited. Only PID 1 and Core
// may have a userspace executable. Also check detached file mappings.
static void audit_process(int pid) {
    char path[64], buf[1024];
    snprintf(path, sizeof path, "/proc/%d", pid);
    int proc = open(path, O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    require(proc >= 0, "FAIL proc");
    check_ref(proc, "root");
    check_ref(proc, "cwd");
    check_ref(proc, "exe");
    DIR *fds = fdopendir(openat(proc, "fd", O_RDONLY | O_DIRECTORY | O_CLOEXEC));
    require(fds != NULL, "FAIL fd dir");
    struct dirent *ent;
    for (;;) {
        errno = 0;
        ent = readdir(fds);
        if (!ent) break;
        if (ent->d_name[0] != '.') check_ref(dirfd(fds), ent->d_name);
    }
    require(!errno, "FAIL fd read");
    closedir(fds);
    close(proc);
    snprintf(path, sizeof path, "/proc/%d/maps", pid);
    FILE *fp = fopen(path, "r");
    require(fp != NULL, "FAIL maps");
    int rows = 0;
    while (fgets(buf, sizeof buf, fp)) {
        unsigned dev;
        require(strchr(buf, '\n') && sscanf(buf, "%*s %*s %*s %x:", &dev) == 1 &&
                dev == 0, "FAIL disk map");
        ++rows;
    }
    require(!ferror(fp) && rows, "FAIL maps read");
    fclose(fp);
}

static void audit(void) {
    isolated();
    audit_mounts();
    audit_modules();
    audit_process(1);
    audit_process(node);
    DIR *procs = opendir("/proc");
    require(procs != NULL, "FAIL proc list");
    for (;;) {
        errno = 0;
        struct dirent *ent = readdir(procs);
        if (!ent) break;
        int pid;
        if (sscanf(ent->d_name, "%d", &pid) != 1 || pid == 1 || pid == node) continue;
        char path[64];
        snprintf(path, sizeof path, "/proc/%d/exe", pid);
        struct stat st;
        require(stat(path,&st) < 0 && errno == ENOENT, "FAIL extra task");
    }
    require(!errno, "FAIL proc read");
    closedir(procs);
}

static int present(void) {
    struct stat st;
    if (stat(DISK, &st) == 0) return 1;
    require(errno == ENOENT && !stat("/sys/class/block", &st), "FAIL SD status");
    return 0;
}

static void protect_card(void) {
    for (int i=0; i<100 && !present(); ++i) usleep(100000);
    require(present(), "FAIL no boot SD");
    int fd = open("/dev/mmcblk0", O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    int one = 1, ro = 0;
    require(fd >= 0 && ioctl(fd, BLKROSET, &one) == 0 &&
            ioctl(fd, BLKROGET, &ro) == 0 && ro == 1, "FAIL SD protect");
    close(fd);
}

static void idle_card(void) {
    require(metric(DISK "/ro", "") == 1, "FAIL SD writable");
    FILE *fp = fopen(DISK "/stat", "r");
    require(fp != NULL, "FAIL disk stats");
    unsigned long writes, sectors, active;
    int fields = fscanf(fp,"%*u %*u %*u %*u %lu %*u %lu %*u %lu", &writes,&sectors,&active);
    fclose(fp);
    require(fields == 3 && !writes && !sectors && !active, "FAIL SD activity");
}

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
