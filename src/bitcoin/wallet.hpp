#include "../security/clear.h"
#ifdef CP10
extern "C" const char *approval(const Review *, char *, int);
#else
extern "C" const char *approval(const char *, char *, int);
#endif

struct Entry {
    char digits[5]{};
    ~Entry() { clear_entry(digits); }
};

#ifdef CP10
static void authorize(const Review& data) {
    const Review *target=&data;
#else
static void authorize(const string& recipient) {
    const char *target=recipient.c_str();
#endif
    for (int attempt=0;attempt<3;attempt++) {
        Entry code;
        if (const char *stop=approval(target,code.digits,attempt)) throw stop;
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
