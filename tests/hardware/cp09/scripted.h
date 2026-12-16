// Only compiled in a separate CI test executable, never in the Pi artifact.
static void open_keys(void) {}
static int event(int confirm) {
    static unsigned n;
    static const int inputs[]={
        RIGHT,LEFT,UP,DOWN,
        NEXT,NEXT,CLICK,CLICK,CLICK,CLICK,HELD,
        NEXT,NEXT,CLICK,DOWN,CLICK,DOWN,CLICK,UP,UP,LEFT,CLICK,HELD
    };
    if (n>=sizeof inputs/sizeof *inputs || confirm!=(inputs[n]==HELD)) return FAULT;
    return inputs[n++];
}
