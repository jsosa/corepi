// Only compiled in a separate CI test executable, never in the Pi artifact.
static void open_keys(void) {}
static int event(int confirm) {
    static unsigned n;
    static const int inputs[]={
        RIGHT,LEFT,UP,DOWN,
#ifdef CP10
        NEXT,NEXT,
#endif
        NEXT,NEXT,CLICK,CLICK,CLICK,CLICK,HELD,
#ifdef CP10
        NEXT,NEXT,
#endif
        NEXT,NEXT,CLICK,DOWN,CLICK,DOWN,CLICK,UP,UP,LEFT,CLICK,HELD
    };
    if (n>=sizeof inputs/sizeof *inputs || confirm!=(inputs[n]==HELD)) return FAULT;
    int raw=inputs[n++];
    if (raw==HELD) raw=NEXT;
    struct button b={0};
    debounce(&b,0,50,confirm);
    debounce(&b,raw,100,confirm);
    return debounce(&b,raw,confirm ? 2100 : 160,confirm);
}
