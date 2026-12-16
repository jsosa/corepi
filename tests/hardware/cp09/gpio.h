// BCM pins per https://www.waveshare.com/wiki/1.3inch_LCD_HAT
static int keys;

static void open_keys(void) {
    struct gpio_v2_line_request req = {
        .offsets={6,19,5,26,13,21,20,16}, .num_lines=8, .consumer="corepi-keys",
        .config={.flags=GPIO_V2_LINE_FLAG_INPUT | GPIO_V2_LINE_FLAG_BIAS_PULL_UP |
                        GPIO_V2_LINE_FLAG_ACTIVE_LOW}
    };
    require(panel>=0, "FAIL LCD");
    int chip=open("/dev/gpiochip0", O_RDONLY|O_CLOEXEC);
    require(chip>=0 && !ioctl(chip,GPIO_V2_GET_LINE_IOCTL,&req), "FAIL buttons");
    keys=req.fd;
    close(chip);
}

static int event(int confirm) {
    long long start=now_ms();
    struct button b={.previous=-1, .since=start};
    for (;;) {
        struct gpio_v2_line_values v={.mask=255};
        if (panel<0 || ioctl(keys,GPIO_V2_LINE_GET_VALUES_IOCTL,&v)) return FAULT;
        long long now=now_ms();
        if (now-start>=90000) return TIMEOUT;
        int k=debounce(&b,(int)v.bits,now,confirm);
        if (k) return k;
        usleep(10000);
    }
}
