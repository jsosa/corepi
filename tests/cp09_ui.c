// Test-only logical events, no actual credentials or transaction data.
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "hardware/cp09/controls.h"
static char lcd[12][21];
static int occupied, events[48], pos;
static const char address[]="bcrt1qabcdefghijklmnopqrstuvwxyz0123456789ab";
static void line(unsigned y,unsigned color,const char *fmt,...) {
    (void)color;
    va_list ap;
    va_start(ap,fmt);
    assert(y<12 && vsnprintf(lcd[y],21,fmt,ap)<=20);
    va_end(ap);
}
static int slot_empty(void) { return !occupied; }
static int event(int hold) {
    assert(pos<48 && events[pos]);
    if (strstr(lcd[1],"RECIPIENT") || strstr(lcd[1],"WRONG CODE")) {
        char full[64];
        snprintf(full,sizeof full,"%s%s%s",lcd[4]+1,lcd[5]+1,lcd[6]+1);
        assert(!strcmp(full,address));
    }
    if (strstr(lcd[1],"TEST CODE")) assert(strspn(lcd[3]," -")==strlen(lcd[3]));
    if (events[pos]==HELD) assert(hold);
    return events[pos++];
}
#include "hardware/cp09/ui.h"
#define SCRIPT(...) do { int seq[]={__VA_ARGS__}; pos=0; memset(events,0,sizeof events); memcpy(events,seq,sizeof seq); } while(0)
int main(void) {
    struct button b={.previous=-1};
    assert(!debounce(&b,NEXT,0,1) && !debounce(&b,NEXT,2500,1));
    assert(!debounce(&b,0,2600,1) && !debounce(&b,0,2650,1));
    assert(!debounce(&b,NEXT,2700,1) && !debounce(&b,NEXT,4699,1));
    assert(!debounce(&b,NEXT|CLICK,4700,1) && !debounce(&b,NEXT,4750,1));
    assert(!debounce(&b,NEXT,7000,1));
    assert(!debounce(&b,0,7100,1) && !debounce(&b,0,7150,1));
    assert(!debounce(&b,NEXT,7200,1) && debounce(&b,NEXT,9200,1)==HELD);
    assert(!debounce(&b,NEXT,9500,1));
    SCRIPT(RIGHT,RIGHT,LEFT,UP,DOWN);
    assert(!calibrate() && pos==5);
    char code[5]={0};
    assert(review("too short",code,0));
    SCRIPT(NEXT,BACK,NEXT,NEXT,CLICK,BACK,BACK,NEXT,CLICK,CANCEL);
    assert(!strcmp(review(address,code,0),"CANCELLED"));
    SCRIPT(NEXT,NEXT,CLICK,CLICK,CLICK,CLICK,NEXT,TIMEOUT);
    assert(!strcmp(review(address,code,0),"TIMED OUT"));
    SCRIPT(NEXT,NEXT,CLICK,CLICK,CLICK,CLICK,BACK,CLICK,DOWN,CLICK,DOWN,CLICK,UP,UP,LEFT,CLICK,HELD);
    assert(!review(address,code,1) && !strcmp(code,"1234"));
    clear_entry(code);
    assert(!code[0] && !code[3]);
    occupied=1;
    SCRIPT(NEXT);
    assert(!strcmp(review(address,code,0),"CHECK DEVICE"));
    puts("PASS CP09 review, keypad, navigation, cancellation, timeout, hold guard and slot checks");
}
