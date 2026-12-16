#include "controls.h"
#ifndef CP09_TEST
#include "gpio.h"
#else
#include "scripted.h"
#endif
#include "ui.h"

static int usable(void) {
#ifdef CP09_TEST
    return slot_empty();
#else
    return panel>=0 && slot_empty();
#endif
}

const char *approval(const char *addr, char *code, int retry) {
    const char *stop=review(addr,code,retry);
    if (!stop && !usable()) stop="CHECK DEVICE";
    return stop;
}
