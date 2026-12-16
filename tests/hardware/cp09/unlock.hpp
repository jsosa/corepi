#include "clear.h"
extern "C" const char *approval(const char *, char *, int);

struct Entry {
    char digits[5]{};
    ~Entry() { clear_entry(digits); }
};

static void authorize(const string& recipient) {
    for (int attempt=0;attempt<3;attempt++) {
        Entry code;
        if (const char *stop=approval(recipient.c_str(),code.digits,attempt)) throw stop;
        check(slot_empty(),"card present");
        locked(core);
        try {
            core.rpc("walletpassphrase",array({string(code.digits),10}),"signer");
            return;
        } catch (const RpcError& err) {
            if (err.code!=-14) throw;
            locked(core);
        }
    }
    throw "WRONG CODE  LIMIT";
}
