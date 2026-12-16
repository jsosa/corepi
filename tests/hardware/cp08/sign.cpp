// Accept only the disposable test case pinned by the trusted boot archive.
#include "../cp05/rpc.hpp"
#include <crypto/sha256.h>

static Node core("/run",18443);
static J policy;

extern "C" int matches(const unsigned char* data, size_t count, const char* psbt) {
    try {
        unsigned char digest[32];
        CSHA256().Write(data,count).Finalize(digest);
        string hex;
        for (unsigned char c : digest) {
            hex += "0123456789abcdef"[c >> 4];
            hex += "0123456789abcdef"[c & 15];
        }
        return policy["wallet"].get_str()==hex && policy["psbt"].get_str()==psbt;
    } catch (...) { return 0; }
}

extern "C" int clean_start() {
    try {
        std::ifstream f("/policy.json");
        string text;
        check(std::getline(f,text) && policy.read(text),"policy");
        core.verify();
        return core.rpc("listwallets").empty() && core.rpc("listwalletdir")["wallets"].empty()
            && core.rpc("getblockcount").getInt<int>()==0;
    } catch (...) { return 0; }
}

extern "C" int slot_empty();
#ifdef CP09
#ifdef CP10
#include "../cp10/policy.hpp"
#endif
#include <string.h>
#include "../cp09/unlock.hpp"
#endif
extern "C" const char* sign_case(const char* psbt, char* out, size_t capacity) {
    try {
        core.verify();
        check(slot_empty(),"card present");
        core.rpc("restorewallet",array({"signer","/run/input.dat",false}));
        locked(core);
#ifdef CP10
        const J decoded=core.rpc("decodepsbt",array({psbt}));
        const Review data=inspect_tx(decoded,policy,[](const string& address) {
            return core.rpc("getaddressinfo",array({address}),"signer");
        });
#else
        const string funding=policy["funding"].get_str(), recipient=policy["recipient"].get_str();
        check(core.rpc("getaddressinfo",array({funding}),"signer")["ismine"].isTrue() &&
              core.rpc("getaddressinfo",array({recipient}),"signer")["ismine"].isFalse(),"ownership");
        J tx=approve(core.rpc("decodepsbt",array({psbt})),policy["inputs"],funding,recipient,"49.99990000");
#endif
        J params=array({psbt,true,"ALL",true,true});
#ifdef CP10
        authorize(data);
#elif defined(CP09)
        check(policy["inputs"].size()==1,"input count");
        authorize(recipient);
#else
        reject(core,"walletpassphrase",array({"wrong",10}),-14);
        locked(core);
        reject(core,"walletprocesspsbt",params,-13);
        check(slot_empty(),"slot changed");
        // Public test label only. No user passphrases are accepted.
        core.rpc("walletpassphrase",array({"CP08 disposable regtest only",10}),"signer");
#endif
        J result;
        try { check(slot_empty(),"card present"); result=core.rpc("walletprocesspsbt",params,"signer"); }
        catch (...) { core.rpc("walletlock",array({}),"signer"); throw; }
        core.rpc("walletlock",array({}),"signer");
        locked(core);
#ifdef CP10
        check(result["complete"].isTrue(),"incomplete");
        compare_signed(decoded,core.rpc("decodepsbt",array({result["psbt"]})));
#else
        check(result["complete"].isTrue() &&
              core.rpc("decodepsbt",array({result["psbt"]}))["tx"].write()==tx.write(),"signed tx");
#endif
        core.rpc("unloadwallet",array({"signer",false}));
        check(core.rpc("listwallets").empty() && slot_empty(),"unload or slot");
        core.verify();
        string encoded=result["psbt"].get_str();
        check(!encoded.empty() && encoded.size()<capacity,"size");
        encoded.copy(out,encoded.size());
        out[encoded.size()]=0;
        return nullptr;
    } catch (const char* reason) {
#ifdef CP09
        try {
            core.rpc("walletlock",array({}),"signer");
            locked(core);
            core.rpc("unloadwallet",array({"signer",false}));
            check(core.rpc("listwallets").empty(),"still loaded");
        } catch (...) { return "STOPPING CORE"; }
#endif
        return reason;
    }
      catch (const RpcError& err) { return err.method; }
      catch (...) { return "signer"; }
}
