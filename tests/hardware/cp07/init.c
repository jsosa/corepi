// CP-07 two-card rehearsal. No writable removable-media path.
#include "../cp06/runtime.h"

#define PART "/dev/mmcblk0p1"
static unsigned char imported[65536], expected[65536];

static void read_fixture(const char *path, unsigned char *dest) {
    int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    struct stat st;
    require(fd >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) &&
            st.st_size == sizeof imported, "FAIL dummy size");
    size_t used = 0;
    while (used < sizeof imported) {
        ssize_t n = read(fd, dest + used, sizeof imported - used);
        require(n > 0, "FAIL dummy read");
        used += n;
    }
    require(!close(fd), "FAIL dummy close");
}

static void prompt(const char *msg, int want_present) {
    line(1, want_present ? 0x07ff : 0x07e0, " %s", msg);
    report("CP07 %s\n", msg);
    long long start = now_ms();
    while (present() != want_present) {
        require(now_ms() - start < 300000, "FAIL SD timeout");
        usleep(200000);
    }
    line(1, 0xffe0, " WAIT");
    sleep(1);
    require(present() == want_present, "FAIL SD changed");
}

static void remove_card(const char *msg) {
    audit();
    idle_card();
    sleep(1);
    idle_card();
    prompt(msg, 0);
    require(rpc_ready() && !present(), "FAIL RPC absent");
    audit();
}

static void import_card(void) {
    prompt("INSERT TEST SD", 1);
    protect_card();
    for (int i=0; i<50 && access(PART, F_OK); ++i) usleep(100000);
    int fd = open(PART, O_RDONLY | O_CLOEXEC | O_NONBLOCK);
    int ro = 0;
    unsigned long long bytes = 0;
    require(fd >= 0 && !ioctl(fd, BLKROGET, &ro) && ro == 1 &&
            !ioctl(fd, BLKGETSIZE64, &bytes) && bytes == 8388608, "FAIL test partition");
    close(fd);
    idle_card();
    unsigned long flags = MS_RDONLY | MS_NODEV | MS_NOSUID | MS_NOEXEC | MS_NOATIME;
    require(!mount(PART, "/media", "vfat", flags, "iocharset=iso8859-1,codepage=437"),
            "FAIL test mount");
    memset(imported, 0, sizeof imported);
    read_fixture("/media/dummy.bin", imported);
    require(!umount("/media"), "FAIL unmount");
    require(!memcmp(imported, expected, sizeof imported), "FAIL dummy bytes");
    remove_card("REMOVE TEST SD");
    require(!memcmp(imported, expected, sizeof imported), "FAIL RAM copy");
}

int main(void) {
    if (getpid() != 1) return 1;
    boot("CP07");
    require(!mount("sysfs", "/sys", "sysfs", MS_RDONLY|MS_NOEXEC|MS_NOSUID|MS_NODEV, NULL),
            "FAIL sysfs");
    protect_card();
    lock_modules();
    read_fixture("/expected", expected);
    start_core();
    line(3, 0xffff, " TWO CARD TEST");
    line(4, 0xffff, " DUMMY DATA ONLY");
    remove_card("REMOVE BOOT SD");
    line(5, 0xffff, " BOOT OUT RPC OK");
    for (int i=1; i<=2; i++) {
        line(6, 0xffff, " ROUND %d OF 2", i);
        import_card();
        line(6+i, 0xffff, " %d RAM 64 KIB OK", i);
        report("CP07 round %d OK\n", i);
    }
    line(9, 0xffff, " UNMOUNT 2 OK");
    line(10, 0xffff, " SD WRITES 0");
    line(11, 0x07ff, " SLOT EMPTY RPC OK");
    require(!present(), "FAIL SD returned");
    finish("PASS");
}
