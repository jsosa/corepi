// CP-08 and CP-09. Each boot archive pins a single disposable regtest fixture.
#define _FILE_OFFSET_BITS 64
#define CP08_REGTEST
#include "../cp07/media.h"
#define OUTPUT MEDIA "/signed.psbt"
static unsigned char wallet[4194304], request[8193], result[16385], copy[16385];
static size_t size;
extern int matches(const unsigned char *, size_t, const char *);
extern int clean_start(void);
extern const char *sign_case(const char *, char *, size_t);
int isolation_ok(void) { isolated(); return 1; }
int slot_empty(void) { return !present(); }

#ifdef CP09
#include "../cp09/interface.h"
#ifdef CP10
#define ID "CP10"
#else
#define ID "CP09"
#endif
#else
#define ID "CP08"
#endif

static size_t load(const char *path, unsigned char *dest, size_t capacity) {
    int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
    struct stat st;
    require(fd >= 0 && !fstat(fd, &st) && S_ISREG(st.st_mode) &&
            st.st_size > 0 && st.st_size <= (off_t)capacity, "FAIL input bounds");
    size_t used = 0;
    while (used < (size_t)st.st_size) {
        ssize_t n = read(fd, dest + used, (size_t)st.st_size - used);
        require(n > 0, "FAIL file read");
        used += n;
    }
    require(!close(fd), "FAIL close");
    return used;
}

static void validate(int exported) {
    require(missing(MEDIA "/kernel.img") && missing(MEDIA "/bootcode.bin") &&
            missing(MEDIA "/probe.gz"), "FAIL boot files");
    size = load(MEDIA "/wallet.dat", wallet, sizeof wallet);
    size_t len = load(MEDIA "/input.psbt", request, sizeof request - 1);
    request[len] = 0;
    require(!memchr(request, 0, len) && matches(wallet, size, (char *)request), "FAIL wrong pair");
    if (exported) {
        len = load(OUTPUT, copy, sizeof copy);
        require(len == strlen((char *)result) && !memcmp(result, copy, len), "FAIL readback");
    } else require(missing(OUTPUT), "FAIL signed exists");
}

static void card(int exporting) {
    int disk = insert_card();
    mount_card(1);
    validate(0);
    require(!umount(MEDIA), "FAIL RO umount");
    if (exporting) {
        line(1, 0xffe0, " WRITING WAIT");
        create_output(disk, OUTPUT, result, strlen((char *)result), validate);
        mount_card(1);
        validate(1);
        require(!umount(MEDIA), "FAIL verify umount");
    }
    check_device(disk, 1);
    require(!close(disk), "FAIL disk close");
    remove_card("REMOVE CARD B", exporting);
}

int main(void) {
    if (getpid() != 1) return 1;
    signal(SIGPIPE, SIG_IGN);
    boot(ID);
#ifdef CP09
    open_keys();
#endif
    require(!mount("sysfs", "/sys", "sysfs", MS_RDONLY|MS_NOEXEC|MS_NOSUID|MS_NODEV, NULL),
            "FAIL sysfs");
    protect_card();
    lock_modules();
    long oom = metric("/proc/vmstat", "oom_kill ");
    start_core();
    require(clean_start() && missing("/run/input.dat"), "FAIL clean boot");
    report(ID " CLEAN BOOT\n");
    line(3, 0xffff, " REGTEST ONLY");
    line(4, 0xffff, " CLEAN BOOT WAL 0");
    remove_card("REMOVE BOOT SD", 0);
#ifdef CP09
    const char *stop=calibrate();
    if (stop) finish(stop);
#endif
    line(5, 0xffff, " 1 IMPORT PAIR");
    card(0);
    audit();
    require(slot_empty(), "FAIL slot");
#ifdef CP09
    page("CHECKING WALLET");
    line(5,ORANGE," KEEP SLOT EMPTY");
#else
    line(1, 0xffe0, " REGTEST SIGNING");
#endif
    int fd = open("/run/input.dat", O_CREAT|O_EXCL|O_WRONLY|O_CLOEXEC, 0600);
    require(fd >= 0 && write(fd, wallet, size) == (ssize_t)size && !close(fd), "FAIL RAM copy");
    long long start = now_ms();
    const char *error = sign_case((char *)request, (char *)result, sizeof result);
    if (error) {
#ifdef CP09
        page("SESSION ENDED");
        line(4,RED," %.19s",error);
        line(6,WHITE," NO EXPORT");
        line(8,MUTED," POWER OFF");
#endif
        report(ID " stage %.32s\n", error);
#ifdef CP09
        if (!strcmp(error,"CANCELLED") || !strcmp(error,"TIMED OUT") ||
            !strcmp(error,"WRONG CODE  LIMIT")) finish(error);
#else
        line(9, 0xffff, "%.19s", error);
#endif
        finish("FAIL signing");
    }
    require(!unlink("/run/input.dat") && slot_empty(), "FAIL cleanup");
    audit();
    char path[64];
    snprintf(path, sizeof path, "/proc/%d/status", node);
    long peak = metric(path, "VmHWM:");
    long avail = metric("/proc/meminfo", "MemAvailable:");
    require(peak > 0 && avail > 0, "FAIL memory");
    report(ID " SIGNED LOCKED UNLOADED\n");
    long long total = now_ms()-start;
    report("Metrics stage_ms=%lld peak_kib=%ld avail_kib=%ld\n", total, peak, avail);
#ifdef CP09
    page("SIGNATURE READY");
    line(5,WHITE," SESSION %lld MS",total);
#else
    line(5, 0xffff, " SIGNED %lld MS", total);
#endif
    line(6, 0xffff, " LOCKED UNLOADED");
    line(7, 0xffff, " PEAK %ld KIB", peak);
    line(8, 0xffff, " AVAIL %ld KIB", avail);
    line(9, 0xffff, " 2 EXPORT SIGNED");
    card(1);
    require(!present() && metric("/proc/vmstat","oom_kill ") == oom, "FAIL slot or OOM");
    line(9, 0xffff, " SIGNED.PSBT OK");
    line(10, 0xffff, " INPUTS UNCHANGED");
    line(11, 0x07ff, " VERIFY ON HOST");
    finish("PASS");
}
