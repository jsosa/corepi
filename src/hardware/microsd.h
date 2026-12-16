#include "../security/isolation.h"

// Bootlin's older userspace headers omit this Linux 6.18 ioctl.
// https://github.com/torvalds/linux/blob/v6.18/include/uapi/linux/fs.h
#ifndef BLKGETDISKSEQ
#define BLKGETDISKSEQ _IOR(0x12, 128, __u64)
#endif

#define CARD "/dev/mmcblk0"
#define PART CARD "p1"
#define MEDIA "/media"
#define FLAGS (MS_NODEV | MS_NOSUID | MS_NOEXEC | MS_NOATIME)

static unsigned long long sequence;

static void prompt(const char *msg, int inserting) {
    line(1, inserting ? 0x07ff : 0x07e0, " %s", msg);
    report("%s %s\n", probe_id, msg);
    long long start = now_ms();
    while (present() != inserting) {
        require(now_ms() - start < 300000, "FAIL SD timeout");
        usleep(200000);
    }
    line(1, 0xffe0, " WAIT");
    sleep(1);
    require(present() == inserting, "FAIL SD changed");
}

static unsigned long long generation(int fd) {
    unsigned long long value = 0;
    require(!ioctl(fd, BLKGETDISKSEQ, &value) && value, "FAIL generation");
    return value;
}

static void check_device(int fd, int ro) {
    int actual = -1;
    require(generation(fd) == sequence && !ioctl(fd, BLKROGET, &actual) &&
            actual == ro, "FAIL media state");
}

static int missing(const char *path) {
    struct stat st;
    return lstat(path, &st) < 0 && errno == ENOENT;
}

static void mount_card(int readonly) {
    int fd = open(PART, O_RDONLY | O_CLOEXEC);
    require(fd >= 0 && missing(CARD "p2"), "FAIL one FAT part");
    check_device(fd, readonly);
    require(!mount(PART, MEDIA, "vfat", FLAGS | (readonly ? MS_RDONLY : 0),
                   "iocharset=iso8859-1,codepage=437,errors=remount-ro"), "FAIL FAT mount");
    check_device(fd, readonly);
    require(!close(fd), "FAIL part close");
}

static void remove_card(const char *msg, int exported) {
    audit();
    // FAT allocation, directory entries, flushes and the data file can
    // span multiple requests. Require quiescence and verify file contents.
    for (int i=0; i<2; ++i) {
        if (i) sleep(1);
        if (!exported) {
            idle_card();
            continue;
        }
        require(metric(DISK "/ro", "") == 1, "FAIL writable");
        FILE *fp = fopen(DISK "/stat", "r");
        unsigned long active;
        require(fp && fscanf(fp, "%*u %*u %*u %*u %*u %*u %*u %*u %lu",
                             &active) == 1 && !active, "FAIL SD busy");
        fclose(fp);
    }
    prompt(msg, 0);
    require(rpc_ready() && !present(), "FAIL RPC absent");
    audit();
}

static int insert_card(void) {
    prompt("INSERT CARD B", 1);
    protect_card();
    for (int i=0; i<50 && access(PART, F_OK); ++i) usleep(100000);
    int disk = open(CARD, O_RDONLY | O_CLOEXEC);
    require(disk >= 0, "FAIL disk open");
    sequence = generation(disk);
    check_device(disk, 1);
    return disk;
}

static void create_output(int disk, const char *path, const unsigned char *bytes,
                          size_t length, void (*validate)(int)) {
    int one = 1, zero = 0;
    idle_card();
    check_device(disk, 1);
    require(!ioctl(disk, BLKROSET, &zero), "FAIL unlock B");
    mount_card(0);
    validate(0);
    check_device(disk, 0);
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    int ok = 0;
    if (fd >= 0) {
        ok = write(fd, bytes, length) == (ssize_t)length;
        if (fsync(fd) || syncfs(fd)) ok = 0;
        if (close(fd)) ok = 0;
    }
    require(!umount(MEDIA), "FAIL RW umount");
    require(!ioctl(disk, BLKROSET, &one), "FAIL relock B");
    check_device(disk, 1);
    require(ok, "FAIL output write");
}
