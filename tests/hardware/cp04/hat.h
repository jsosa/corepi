// Pi Zero test output only. Waveshare 1.3inch LCD HAT, SKU 14972.
// Explicitly enabled on the kernel command line. No input or wallet functions.
#include <linux/gpio.h>
#include <stdarg.h>
#include <stdint.h>

static int panel = -1;
enum { CLK=1, MOSI=2, CS=4, DC=8, RESET_N=16, LIGHT=32 };

static void pins(unsigned bits) {
    struct gpio_v2_line_values values = {.bits=bits, .mask=63};
    if (panel >= 0 && ioctl(panel, GPIO_V2_LINE_SET_VALUES_IOCTL, &values) < 0) {
        close(panel);
        panel = -1;
        puts("Pi LCD GPIO write failed");
    }
}

// Mode 0, MSB first. Data settles before each rising clock edge.
static void send_byte(unsigned flags, unsigned value) {
    for (int i = 7; i >= 0; --i) {
        unsigned base = flags | RESET_N | LIGHT | (((value >> i) & 1) ? MOSI : 0);
        pins(base);
        pins(base | CLK);
    }
}

static void command(unsigned code) {
    pins(RESET_N | LIGHT | CS);
    send_byte(0, code);
}

static void window(unsigned reg, unsigned first, unsigned last) {
    command(reg);
    send_byte(DC, 0);
    send_byte(DC, first);
    send_byte(DC, 0);
    send_byte(DC, last);
}

// Five columns per glyph, least significant bit at the top.
static const uint8_t glyphs[91][5] = {
    ['0']={62,81,73,69,62}, ['1']={0,66,127,64,0}, ['2']={66,97,81,73,70},
    ['3']={33,65,69,75,49}, ['4']={24,20,18,127,16}, ['5']={39,69,69,69,57},
    ['6']={60,74,73,73,48}, ['7']={1,113,9,5,3}, ['8']={54,73,73,73,54},
    ['9']={6,73,73,41,30}, ['A']={126,9,9,9,126}, ['B']={127,73,73,73,54},
    ['C']={62,65,65,65,34}, ['D']={127,65,65,34,28}, ['E']={127,73,73,73,65},
    ['F']={127,9,9,9,1}, ['G']={62,65,73,73,122}, ['H']={127,8,8,8,127},
    ['I']={0,65,127,65,0}, ['J']={32,64,65,63,1}, ['K']={127,8,20,34,65},
    ['L']={127,64,64,64,64}, ['M']={127,2,12,2,127}, ['N']={127,4,8,16,127},
    ['O']={62,65,65,65,62}, ['P']={127,9,9,9,6}, ['Q']={62,65,81,33,94},
    ['R']={127,9,25,41,70}, ['S']={38,73,73,73,50}, ['T']={1,1,127,1,1},
    ['U']={63,64,64,64,63}, ['V']={31,32,64,32,31}, ['W']={63,64,56,64,63},
    ['X']={99,20,8,20,99}, ['Y']={7,8,112,8,7}, ['Z']={97,81,73,69,67},
    ['.']={0,96,96,0,0}, ['-']={8,8,8,8,8}, ['+']={8,8,62,8,8}
};

#ifdef CP09
#include "../cp09/display.h"
#else
static void line(unsigned row, unsigned color, const char *format, ...) {
    if (panel < 0 || row >= 12) return;
    char text[21] = {0};
    va_list ap;
    va_start(ap, format);
    vsnprintf(text, sizeof text, format, ap);
    va_end(ap);
    window(0x2a, 0, 239);
    window(0x2b, row*20, row*20+19);
    command(0x2c);
    for (unsigned y=0; y<20; ++y) {
        for (unsigned x=0; x<240; ++x) {
            unsigned c = (unsigned char)text[x/12];
            if (c >= 'a' && c <= 'z') c -= 'a'-'A';
            unsigned col = (x%12)/2;
            int ink = c < 91 && col < 5 && y >= 3 && y < 17 &&
                      (glyphs[c][col] & (1u << ((y-3)/2)));
            unsigned pixel = ink ? color : 0;
            send_byte(DC, pixel >> 8);
            send_byte(DC, pixel);
        }
    }
    pins(RESET_N | LIGHT | CS);
}

#endif

static void start_hat(const char *title) {
    char args[4096];
    FILE *f = fopen("/proc/cmdline", "r");
    if (!f) return;
    int enabled = 0;
    while (fscanf(f, "%4095s", args) == 1)
        if (!strcmp(args, "corepi.lcd=waveshare13")) enabled = 1;
    fclose(f);
    if (!enabled) return;

    int chip = open("/dev/gpiochip0", O_RDONLY|O_CLOEXEC);
    struct gpio_v2_line_request req = {
        .offsets = {11,10,8,25,27,24}, .num_lines=6, .consumer="corepi-lcd",
        .config = {.flags=GPIO_V2_LINE_FLAG_OUTPUT}
    };
    if (chip < 0 || ioctl(chip, GPIO_V2_GET_LINE_IOCTL, &req) < 0) {
        if (chip >= 0) close(chip);
        puts("Pi LCD GPIO unavailable");
        return;
    }
    close(chip);
    panel = req.fd;
    pins(CS | LIGHT);
    usleep(30000);
    pins(CS | LIGHT | RESET_N);
    usleep(150000);
    command(0x11); // Sleep out
    usleep(150000);
    command(0x36); send_byte(DC, 0); // Native orientation, zero offset
    command(0x3a); send_byte(DC, 0x05); // RGB565
    command(0x21); // Inversion on
    command(0x13);
    command(0x29);
    usleep(20000);
    line(0, 0x07ff, "%s", title);
    line(1, 0xffe0, " STARTING");
    for (unsigned i=2; i<12; ++i) line(i, 0, " ");
    if (panel >= 0) puts("Pi LCD GPIO initialized");
}
