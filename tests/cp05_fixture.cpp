// Native negative tests. No daemon, wallet or RPC input.
#include "hardware/cp05/benchmark.cpp"

extern "C" long sample(const char*, const char*) { return -1; }
extern "C" void display(int, const char*) {}
extern "C" int isolation_ok() { return 0; }

int main() {
    J ref=object({{"txid","fixture"},{"vout",0}});
    J refs=array({ref});
    J out=object({{"scriptPubKey",object({{"address","recipient"}})},
                  {"value",J(J::VNUM,"49.99990000")}});
    J utxo=object({{"amount",J(J::VNUM,"50.00000000")},
                   {"scriptPubKey",object({{"address","funding"}})}});
    J input=object({{"witness_utxo",utxo}});
    J tx=object({{"vin",refs},{"vout",array({out})}});
    J good=object({{"psbt_version",0},{"inputs",array({input})},
                   {"fee",J(J::VNUM,"0.00010000")},{"tx",tx}});
    auto validate=[&](const J& decoded) {
        approve(decoded,refs,"funding","recipient","49.99990000");
    };
    validate(good);
    int rejected=0;
    auto bad=[&](string field, J replacement) {
        J changed=good;
        changed.pushKV(field,replacement);
        try { validate(changed); }
        catch (const char*) { ++rejected; return; }
        catch (const J::type_error&) { ++rejected; return; }
        throw "bad fixture accepted";
    };
    bad("psbt_version",2);
    bad("fee",J(J::VNUM,"0.10000000"));
    bad("inputs",array({J(J::VOBJ)}));
    bad("inputs",array({input,input}));
    for (const char* key : {"partial_signatures","final_scriptwitness","final_scriptSig","sighash"}) {
        J changed=input;
        changed.pushKV(key,"NONE");
        bad("inputs",array({changed}));
    }
    J changed_tx=tx;
    changed_tx.pushKV("vout",array({out,out}));
    bad("tx",changed_tx);
    out.pushKV("scriptPubKey",object({{"address","other"}}));
    changed_tx.pushKV("vout",array({out}));
    bad("tx",changed_tx);
    ref.pushKV("vout",1);
    changed_tx=tx;
    changed_tx.pushKV("vin",array({ref}));
    bad("tx",changed_tx);
    printf("PASS CP05 valid fixture and %d rejections\n",rejected);
}
