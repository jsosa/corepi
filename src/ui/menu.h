// Single pinned CP-09 fixture. No transaction text or input is sent to serial.
#include "../security/clear.h"
enum { WHITE=0xffff, ORANGE=0xfd00, MUTED=0x9d56, GREEN=0x67ef, RED=0xfa08 };
static int directions[4];

static void page(const char *title) {
    line(0,ORANGE," COREPI   REGTEST");
    line(1,WHITE," %s",title);
    for (int i=2;i<12;i++) line(i,0,"");
}

static const char *aborted(int k) {
    if (k==CANCEL) return "CANCELLED";
    if (k==TIMEOUT) return "TIMED OUT";
    if (k==FAULT || !slot_empty()) return "CHECK DEVICE";
    return NULL;
}

// Learn physical directions with the joystick on the left. No persistent state.
static const char *calibrate(void) {
    static const char *names[]={"UP","DOWN","LEFT","RIGHT"};
    int used=0;
    page("LEFT JOYSTICK");
    line(4,MUTED," CHECK DIRECTIONS");
    line(9,MUTED," 3 CANCEL");
    for (int i=0;i<4;) {
        line(6,ORANGE," PUSH %s",names[i]);
        int k=event(0);
        const char *stop=aborted(k);
        if (stop) return stop;
        if (k>=UP && k<=RIGHT && !(used&k)) {
            directions[i++]=k;
            used|=k;
        }
    }
    page("CONTROLS READY");
    return NULL;
}

static void keypad(int cursor, int count) {
    line(3,WHITE," %.*s",count,"----");
    for (int i=0;i<4;i++) {
        char row[]="   1   2   3";
        for (int j=0;j<3;j++) {
            int n=i*3+j;
            row[3+4*j]=n<10 ? '0'+(n+1)%10 : ' ';
            if (n==cursor) row[2+4*j]='+';
        }
        line(5+i,cursor/3==i ? ORANGE : WHITE,"%s",row);
    }
}

#ifdef CP10
#include "review.h"
#include "review_pages.h"
enum { ENTRY=4, CONFIRM=5 };
static const char *review(const Review *addr, char code[5], int retry) {
#else
enum { ENTRY=2, CONFIRM=3 };
static const char *review(const char *addr, char code[5], int retry) {
    if (strlen(addr)!=44 || strncmp(addr,"bcrt1q",6) ||
        strspn(addr,"abcdefghijklmnopqrstuvwxyz0123456789")!=44) return "ADDRESS FORMAT";
#endif
    int step=0, count=0, cursor=0;
    for (;;) {
        clear_entry(code);
        count=cursor=0;
#ifdef CP10
        if (step<ENTRY) {
            show_review(addr,step,retry);
#else
        if (step==0) {
            page(retry ? "WRONG CODE  RETRY" : "RECIPIENT  1 OF 2");
            line(3,MUTED," SEND TO");
            for (int i=0;i<3;i++) line(4+i,WHITE," %.16s",addr+16*i);
            line(8,ORANGE," 49.99990000 BTC");
            line(10,GREEN," 1 NEXT");
            line(11,MUTED," 3 CANCEL");
        } else if (step==1) {
            page("TOTALS  2 OF 2");
            line(3,WHITE," SEND  49.99990000");
            line(4,WHITE," FEE    0.00010000");
            line(5,WHITE," CHANGE 0.00000000");
            line(7,ORANGE," TOTAL 50 BTC");
            line(8,MUTED," 1 INPUT   1 OUTPUT");
            line(10,GREEN," 1 ENTER CODE");
            line(11,MUTED," 2 BACK    3 CANCEL");
#endif
        } else if (step==ENTRY) {
            page("TEST CODE  4 DIGITS");
            line(9,WHITE," PRESS STICK TO ADD");
            line(10,MUTED," 2 DELETE OR BACK");
            line(11,MUTED," 3 CANCEL");
        } else {
            // Only reached directly from the last digit below.
            return "BAD PAGE";
        }
        for (;;) {
            if (step==ENTRY) keypad(cursor,count);
            int k=event(step==CONFIRM);
            const char *stop=aborted(k);
            if (stop) return stop;
            if (k==BACK) {
                if (count && step==ENTRY) { code[--count]=0; continue; }
                if (step) { step--; break; }
            }
            if (step<ENTRY && k==NEXT) { step++; retry=0; break; }
            if (step==CONFIRM && k==HELD) {
                page("SIGNING");
                line(5,ORANGE," KEEP SLOT EMPTY");
                return NULL;
            }
            if (step!=ENTRY) continue;
            if (k==directions[0] && cursor>=3) cursor-=3;
            if (k==directions[1] && cursor<7) cursor+=3;
            if (k==directions[2] && cursor%3) cursor--;
            if (k==directions[3] && cursor%3<2 && cursor<9) cursor++;
            if (k==CLICK && count<4) {
                code[count++]='0'+(cursor+1)%10;
                if (count==4) {
                    step=CONFIRM;
                    page("CONFIRM SIGNING");
#ifdef CP10
                    line(2,MUTED," WALLET DEBIT");
                    line(3,WHITE," %s BTC",addr->debit);
                    line(4,WHITE," FEE %u SAT",addr->fee_sat);
#else
                    line(3,WHITE," TOTAL 50 BTC");
                    line(4,WHITE," FEE 10000 SAT");
#endif
                    line(6,ORANGE," HOLD KEY1 FOR 2S");
                    line(7,MUTED," SHORT TAP IGNORED");
                    line(10,MUTED," 2 REENTER CODE");
                    line(11,MUTED," 3 CANCEL");
                }
            }
        }
    }
}
