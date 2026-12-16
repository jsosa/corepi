// Synthetic decoded values only. QEMU separately exercises the same policy with Core.
#include "../src/bitcoin/rpc.hpp"
#include "../src/security/policy.hpp"

static J number(string s) { return J(J::VNUM,s); }
static J with(J value,const string& key,const J& replacement) {
    value.pushKV(key,replacement);
    return value;
}

int main() {
    const string f="bcrt1q"+string(38,'a'), a="bcrt1q"+string(38,'b'),
                 c="bcrt1q"+string(38,'c'), b="bcrt1q"+string(38,'d');
    auto script=[](const string& addr) {
        return object({{"address",addr},{"type","witness_v0_keyhash"}});
    };
    auto vin=[](int id) {
        return object({{"txid",to_string(id)},{"vout",0},{"sequence",number("4294967295")},
                       {"scriptSig",object({{"hex",""}})}});
    };
    auto out=[&](int i,string addr,string amount) {
        return object({{"n",i},{"value",number(amount)},{"scriptPubKey",script(addr)}});
    };
    const J prev=object({{"amount",number("50.00000000")},{"scriptPubKey",script(f)}});
    const J input=object({{"witness_utxo",prev}}), empty(J::VOBJ);
    const J x=out(0,a,"12.34567890"), y=out(1,c,"80.99990000"), z=out(2,b,"6.65432110");
    const J tx=object({{"vin",array({vin(0),vin(1)})},{"vout",array({x,y,z})},{"version",2},{"locktime",0}});
    const J trusted=object({{"funding",f},{"change",c},{"inputs",tx["vin"]},
        {"outputs",array({array({a,"12.34567890"}),array({c,"80.99990000"}),array({b,"6.65432110"})})}});
    const J good=object({{"tx",tx},{"fee",number("0.00010000")},{"psbt_version",0},
        {"global_xpubs",array({})},{"unknown",empty},{"proprietary",array({})},
        {"inputs",array({input,input})},{"outputs",array({empty,empty,empty})}});
    string lie;
    auto lookup=[&](string addr) {
        return object({{"ismine",(addr==c || addr==f)!=(addr==lie)},{"ischange",addr==c}});
    };
    Review r=inspect_tx(good,trusted,lookup);
    check(r.change_index==1 && string(r.sent)=="19.00000000" && string(r.debit)=="19.00010000"
          && r.fee_sat==10000 && string(r.address[2])==b,"review");
    compare_signed(good,good);
    int count=0;
    auto bad=[&](J v,bool after=false,string expected="") {
        try {
            if (after) compare_signed(good,v);
            else inspect_tx(v,trusted,lookup);
        } catch (const char *why) {
            check(expected.empty() || expected==why,"wrong rejection");
            ++count; return;
        }
        throw "unsafe acceptance";
    };
    for (auto addr : {a,c,f}) { lie=addr; bad(good); }
    lie.clear();
    for (auto key : {"partial_signatures","final_scriptwitness","sighash","non_witness_utxo"})
        bad(with(good,"inputs",array({input,with(input,key,"NONE")})));
    bad(with(good,"inputs",array({empty,input})));
    bad(with(good,"outputs",array({empty,with(empty,"change",true),empty})));
    bad(with(good,"tx",with(tx,"vin",array({vin(0),vin(0)}))));
    bad(with(good,"tx",with(tx,"locktime",1)));
    bad(with(good,"tx",with(tx,"vout",array({x,y}))));
    bad(with(good,"tx",with(tx,"vout",array({x,x,z}))));
    bad(with(good,"fee",number("0.00010001")));
    bad(with(good,"fee",number("1e-4")));
    bad(with(good,"fee",number("-0.00010000")));
    bad(with(good,"fee","0.00010000"));
    const J high=with(good,"tx",with(tx,"vout",array({x,out(1,c,"80.99989999"),z})));
    bad(with(high,"fee",number("0.00010001")),false,"FEE TOO HIGH");
    bad(high,true);
    bad(with(good,"tx",with(tx,"vout",array({z,y,x}))),true);
    bad(with(good,"inputs",array({input,empty})),true);
    bad(with(good,"fee",number("0.00020000")),true);
    printf("PASS CP10 review and %d rejections\n",count);
}
