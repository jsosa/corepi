// CP-07 transport test. The only writable descriptor is an exclusive
// handle to the second partition of the exact shared-card fixture.
#include "../cp06/runtime.h"

// Bootlin's older userspace headers omit this Linux 6.18 ioctl.
// https://github.com/torvalds/linux/blob/v6.18/include/uapi/linux/fs.h
#ifndef BLKGETDISKSEQ
#define BLKGETDISKSEQ _IOR(0x12, 128, __u64)
#endif

#define CARD "/dev/mmcblk0"
#define WALLET CARD "p1"
#define TX CARD "p2"
#define PART_SIZE (8 * 1024 * 1024)
#define TX_START (9 * 1024 * 1024)
#define IMAGE_SIZE (TX_START + PART_SIZE)
#define SLOT (162 * 512)
#define WALLET_DATA (1024 * 1024 + 161 * 512)
#define REQUEST (TX_START + 161 * 512)

static unsigned char expected[IMAGE_SIZE], imported[65536], request[512];
static unsigned char block[65536] __attribute__((aligned(4096)));
static const unsigned char receipt[512] __attribute__((aligned(4096))) =
    "COREPI CP07 TEST RECEIPT ONLY\n";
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

static void verify_image(int disk) {
    check_device(disk, 1);
    for (size_t i = 0; i < IMAGE_SIZE; i += sizeof block) {
        require(pread(disk, block, sizeof block, i) == sizeof block, "FAIL media read");
        require(!memcmp(block, expected + i, sizeof block), "FAIL image bytes");
    }
    check_device(disk, 1);
}

static void partition(const char *path, const char *start, long sector) {
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    unsigned long long size = 0;
    require(fd >= 0 && metric(start, "") == sector &&
            !ioctl(fd, BLKGETSIZE64, &size) && size == PART_SIZE, "FAIL partition");
    check_device(fd, 1);
    require(!close(fd), "FAIL part close");
}

static void mount_ro(const char *part) {
    unsigned long flags = MS_RDONLY | MS_NODEV | MS_NOSUID | MS_NOEXEC | MS_NOATIME;
    require(!mount(part, "/media", "vfat", flags, "iocharset=iso8859-1,codepage=437"),
            "FAIL test mount");
}

static void check_files(void) {
    mount_ro(WALLET);
    read_file("/media/dummy.bin", imported, sizeof imported);
    require(!umount("/media"), "FAIL wallet umount");
    require(!memcmp(imported, expected + WALLET_DATA, sizeof imported), "FAIL wallet data");
    mount_ro(TX);
    read_file("/media/request.bin", request, sizeof request);
    read_file("/media/result.bin", block, sizeof receipt);
    require(!umount("/media"), "FAIL tx umount");
    require(!memcmp(request, expected + REQUEST, sizeof request) &&
            !memcmp(block, expected + TX_START + SLOT, sizeof receipt), "FAIL tx data");
}

static void export_test(int disk) {
    int one = 1, zero = 0;
    int wallet = open(WALLET, O_RDONLY | O_CLOEXEC);
    require(wallet >= 0 && !ioctl(wallet, BLKROSET, &one), "FAIL wallet RO");
    check_device(wallet, 1);
    verify_image(disk);
    idle_card();
    // No mounts. Keep B1 explicitly read-only while enabling B2.
    require(!ioctl(disk, BLKROSET, &zero), "FAIL unlock B2");
    check_device(wallet, 1);
    int out = open(TX, O_RDWR | O_EXCL | O_CLOEXEC | O_DIRECT | O_DSYNC);
    int logical = 0;
    require(out >= 0 && !ioctl(out, BLKSSZGET, &logical) && logical == 512,
            "FAIL output slot");
    check_device(out, 0);
    require(pread(out, block, 512, SLOT) == 512 &&
            !memcmp(block, expected + TX_START + SLOT, 512), "FAIL slot changed");
    // The slot is RESULT.BIN cluster 3. No media-derived offsets or data.
    int written = pwrite(out, receipt, sizeof receipt, SLOT) == sizeof receipt;
    int synced = !fsync(out);
    int closed = !close(out);
    require(!ioctl(disk, BLKROSET, &one), "FAIL relock");
    check_device(wallet, 1);
    require(!close(wallet) && written && synced && closed, "FAIL export");
    memcpy(expected + TX_START + SLOT, receipt, sizeof receipt);
    verify_image(disk);
}

static void remove_card(const char *msg, int wrote) {
    audit();
    for (int i=0; i<2; ++i) {
        if (i) sleep(1);
        if (!wrote) {
            idle_card();
            continue;
        }
        require(metric(DISK "/ro", "") == 1, "FAIL writable");
        FILE *fp = fopen(DISK "/stat", "r");
        unsigned long writes, sectors, active;
        require(fp && fscanf(fp, "%*u %*u %*u %*u %lu %*u %lu %*u %lu",
                &writes, &sectors, &active) == 3 && writes == 1 && sectors == 1 &&
                !active, "FAIL write count");
        fclose(fp);
    }
    prompt(msg, 0);
    require(rpc_ready() && !present(), "FAIL RPC absent");
    audit();
}

static void round_trip(int n) {
    prompt("INSERT SHARED B", 1);
    protect_card();
    int disk = open(CARD, O_RDONLY | O_CLOEXEC | O_DIRECT);
    require(disk >= 0, "FAIL disk open");
    sequence = generation(disk);
    verify_image(disk);
    partition(WALLET, DISK "/mmcblk0p1/start", 2048);
    partition(TX, DISK "/mmcblk0p2/start", TX_START / 512);
    check_files();
    if (n == 2) {
        line(1, 0xffe0, " WRITING WAIT");
        export_test(disk);
        check_files();
    }
    require(!close(disk), "FAIL disk close");
    remove_card("REMOVE SHARED B", n == 2);
    require(!memcmp(imported, expected + WALLET_DATA, sizeof imported) &&
            !memcmp(request, expected + REQUEST, sizeof request), "FAIL RAM copy");
    report("CP07 round %d OK\n", n);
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
    line(3, 0xffff, " SHARED B TEST");
    line(4, 0xffff, " DUMMY DATA ONLY");
    remove_card("REMOVE BOOT SD", 0);
    line(5, 0xffff, " BOOT OUT RPC OK");
    const char *labels[] = {"IMPORT RO OK", "SYNC 512 B OK", "READBACK OK"};
    for (int i=1; i<=3; ++i) {
        line(6, 0xffff, " ROUND %d OF 3", i);
        round_trip(i);
        line(6+i, 0xffff, " %d %s", i, labels[i-1]);
    }
    line(10, 0xffff, " B1 SAME B2 SLOT OK");
    line(11, 0x07ff, " SLOT EMPTY RPC OK");
    require(!present(), "FAIL SD returned");
    finish("PASS");
}
