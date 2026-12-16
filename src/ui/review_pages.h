// Render in actual output order, with change explicitly marked.
static void show_review(const Review *r, int step, int retry) {
    if (step<3) {
        int change=step==r->change_index;
        int number=step+1-(step>r->change_index);
        page(retry ? "WRONG CODE  RETRY" : "REVIEW OUTPUTS");
        if (change) line(3,GREEN," VERIFIED CHANGE");
        else line(3,MUTED," RECIPIENT %d OF 2",number);
        for (int i=0;i<3;i++) line(4+i,WHITE," %.16s",r->address[step]+16*i);
        line(8,ORANGE," %s BTC",r->amount[step]);
        line(10,GREEN," 1 NEXT      %d OF 4",step+1);
    } else {
        page("TOTALS BTC   4 OF 4");
        line(2,MUTED," 2 INPUTS  3 OUTPUTS");
        line(3,WHITE," IN  2 X 50 BTC");
        line(4,WHITE," SEND %s",r->sent);
        line(5,WHITE," CHANGE %s",r->amount[r->change_index]);
        line(6,WHITE," FEE  %u SAT",r->fee_sat);
        line(7,ORANGE," DEBIT %s",r->debit);
        line(8,MUTED," SIGHASH ALL");
        line(10,GREEN," 1 ENTER CODE");
    }
    line(11,MUTED,step ? " 2 BACK    3 CANCEL" : "           3 CANCEL");
}
