#define CP10
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "hardware/cp09/controls.h"
#include "hardware/cp10/review.h"

static char lcd[12][21];
static Review data={.amount={"12.34567890","80.99990000","6.65432110"},
                    .sent="19.00000000",.debit="19.00010000",.change_index=1,.fee_sat=10000};
static void line(unsigned y,unsigned color,const char *fmt,...) {
    (void)color;
    va_list ap;
    va_start(ap,fmt);
    assert(y<12 && vsnprintf(lcd[y],21,fmt,ap)<=20);
    va_end(ap);
}
static int slot_empty(void) {return 1;}
static int event(int hold) {
    static unsigned pos;
    static const int seq[]={UP,DOWN,LEFT,RIGHT,NEXT,BACK,NEXT,NEXT,NEXT,NEXT,
                            CLICK,CLICK,CLICK,CLICK,HELD};
    assert(pos<sizeof seq/sizeof *seq);
    if (pos>=4 && pos<=8) {
        int i=pos==4 || pos==6 ? 0 : pos==8 ? 2 : 1;
        char addr[64];
        snprintf(addr,sizeof addr,"%s%s%s",lcd[4]+1,lcd[5]+1,lcd[6]+1);
        assert(!strcmp(addr,data.address[i]) && strstr(lcd[8],data.amount[i]));
        assert(strstr(lcd[3],i==1 ? "VERIFIED CHANGE" : i==0 ? "RECIPIENT 1" : "RECIPIENT 2"));
    }
    if (pos==9) {
        assert(strstr(lcd[4],data.sent) && strstr(lcd[5],data.amount[1]));
        assert(strstr(lcd[6],"10000 SAT") && strstr(lcd[7],data.debit));
    }
    if (hold) assert(pos==14 && strstr(lcd[3],data.debit));
    return seq[pos++];
}
#include "hardware/cp09/ui.h"
int main(void) {
    (void)debounce;
    for (int i=0;i<3;i++) memset(data.address[i],'a'+i,44);
    char code[5];
    assert(!calibrate() && !review(&data,code,0));
    puts("PASS CP10 all review pages, back navigation, amounts and complete addresses");
}
