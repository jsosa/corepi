// CP-07 file transport only. Never write a block device or overwrite a file.
#define _FILE_OFFSET_BITS 64
#include "../cp06/runtime.h"

// Bootlin's older userspace headers omit this Linux 6.18 ioctl.
// https://github.com/torvalds/linux/blob/v6.18/include/uapi/linux/fs.h
#ifndef BLKGETDISKSEQ
#define BLKGETDISKSEQ _IOR(0x12, 128, __u64)
#endif

#define CARD "/dev/mmcblk0"
#define PART CARD "p1"
#define MEDIA "/media"
#define RESULT MEDIA "/CP07.OK"
#define FLAGS (MS_NODEV | MS_NOSUID | MS_NOEXEC | MS_NOATIME)

static unsigned char imported[65536], request[512];
static unsigned char expected[sizeof imported + sizeof request];
static const unsigned char receipt[] = "COREPI CP07 TEST RECEIPT ONLY\n";
static unsigned long long sequence;

static void read_file(const char *path, unsigned char *dest, size_t size) {
    int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    struct stat st;
    require(fd >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) &&
            st.st_size >= 0 && (size_t)st.st_size == size, "FAIL file size");
    size_t used = 0;
    while (used < size) {
        ssize_t n = read(fd, dest + used, size - used);
        require(n > 0, "FAIL file read");
        used += n;
    }
    require(!close(fd), "FAIL file close");
}

static void prompt(const char *msg, int inserting) {
    line(1, inserting ? 0x07ff : 0x07e0, " %s", msg);
    report("CP07 %s\n", msg);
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

static void check_files(int exported) {
    require(missing(MEDIA "/kernel.img") && missing(MEDIA "/bootcode.bin") &&
            missing(MEDIA "/probe.gz"), "FAIL boot files");
    read_file(MEDIA "/wallet.dat", imported, sizeof imported);
    require(!memcmp(imported, expected, sizeof imported), "FAIL wallet.dat");
    read_file(MEDIA "/input.psbt", request, sizeof request);
    require(!memcmp(request, expected + sizeof imported, sizeof request), "FAIL input.psbt");
    if (exported) {
        unsigned char result[sizeof receipt - 1];
        read_file(RESULT, result, sizeof result);
        require(!memcmp(result, receipt, sizeof result), "FAIL receipt bytes");
    } else {
        require(missing(RESULT), "FAIL CP07.OK exists");
    }
}

static void check_ro(int exported) {
    mount_card(1);
    check_files(exported);
    require(!umount(MEDIA), "FAIL RO umount");
}

static void export_test(int disk) {
    int one = 1, zero = 0;
    idle_card();
    check_device(disk, 1);
    require(!ioctl(disk, BLKROSET, &zero), "FAIL unlock B");
    mount_card(0);
    check_files(0);
    check_device(disk, 0);
    int fd = open(RESULT, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0600);
    int ok = 0;
    if (fd >= 0) {
        ok = write(fd, receipt, sizeof receipt - 1) == sizeof receipt - 1;
        if (fsync(fd) || syncfs(fd)) ok = 0;
        if (close(fd)) ok = 0;
    }
    require(!umount(MEDIA), "FAIL RW umount");
    require(!ioctl(disk, BLKROSET, &one), "FAIL relock B");
    check_device(disk, 1);
    require(ok, "FAIL receipt write");
    check_ro(1);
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

static void round_trip(int verify) {
    prompt("INSERT CARD B", 1);
    protect_card();
    for (int i=0; i<50 && access(PART, F_OK); ++i) usleep(100000);
    int disk = open(CARD, O_RDONLY | O_CLOEXEC);
    require(disk >= 0, "FAIL disk open");
    sequence = generation(disk);
    check_device(disk, 1);
    check_ro(verify);
    if (!verify) {
        line(7, 0xffff, " INPUTS RO OK");
        line(1, 0xffe0, " WRITING WAIT");
        export_test(disk);
        line(8, 0xffff, " CP07.OK SYNCED");
    }
    check_device(disk, 1);
    require(!close(disk), "FAIL disk close");
    remove_card("REMOVE CARD B", !verify);
    report("CP07 round %d OK\n", verify + 1);
}

int main(void) {
    if (getpid() != 1) return 1;
    boot("CP07");
    require(!mount("sysfs", "/sys", "sysfs", MS_RDONLY|MS_NOEXEC|MS_NOSUID|MS_NODEV, NULL),
            "FAIL sysfs");
    protect_card();
    lock_modules();
    read_file("/expected", expected, sizeof expected);
    start_core();
    line(3, 0xffff, " FAT FILE TEST");
    line(4, 0xffff, " DUMMY DATA ONLY");
    remove_card("REMOVE BOOT SD", 0);
    line(5, 0xffff, " BOOT OUT RPC OK");
    for (int i=0; i<2; ++i) {
        line(6, 0xffff, " ROUND %d OF 2", i+1);
        round_trip(i);
    }
    line(9, 0xffff, " INPUTS UNCHANGED");
    line(10, 0xffff, " READBACK OK");
    line(11, 0x07ff, " SLOT EMPTY RPC OK");
    require(!present(), "FAIL SD returned");
    finish("PASS");
}
