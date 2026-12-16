#include "../hardware/controls.h"
#ifndef CP09_TEST
#include "../hardware/gpio.h"
#else
#include "../../tests/hardware/cp09/scripted.h"
#endif
#include "menu.h"

static int usable(void) {
#ifdef CP09_TEST
    return slot_empty();
#else
    return panel>=0 && slot_empty();
#endif
}

#ifdef CP10
const char *approval(const Review *addr, char *code, int retry) {
#else
const char *approval(const char *addr, char *code, int retry) {
#endif
    const char *stop=review(addr,code,retry);
    if (!stop && !usable()) stop="CHECK DEVICE";
    return stop;
}
