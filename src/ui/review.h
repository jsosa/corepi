#pragma once
// C interface to the exact transaction checked by Core and the review policy.
typedef struct {
    char address[3][45];
    char amount[3][13];
    int change_index;
    char sent[13], debit[13];
    unsigned fee_sat;
} Review;
