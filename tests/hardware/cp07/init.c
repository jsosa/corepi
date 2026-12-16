// CP-07 file transport only. Never write a block device or overwrite a file.
#define _FILE_OFFSET_BITS 64
#include "media.h"
#define RESULT MEDIA "/CP07.OK"

static unsigned char imported[65536], request[512];
static unsigned char expected[sizeof imported + sizeof request];
static const unsigned char receipt[] = "COREPI CP07 TEST RECEIPT ONLY\n";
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

static void round_trip(int verify) {
    int disk = insert_card();
    check_ro(verify);
    if (!verify) {
        line(7, 0xffff, " INPUTS RO OK");
        line(1, 0xffe0, " WRITING WAIT");
        create_output(disk, RESULT, receipt, sizeof receipt - 1, check_files);
        check_ro(1);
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
