#pragma once
#include "../ui/review.h"
#include <cstdint>
#include <cstring>

// Only Core's decoded decimal JSON amounts. The fixture has two independently
// checked 50 BTC prevouts. Bound every term before doing arithmetic.
static int64_t sats(const J& value) {
    const string& s=value.getValStr();
    check(value.isNum() && s.size()>=10 && s.size()<=12 && s[s.size()-9]=='.',"amount format");
    int64_t n=0;
    for (size_t i=0;i<s.size();i++) {
        if (i==s.size()-9) continue;
        check(s[i]>='0' && s[i]<='9',"amount digit");
        n=n*10+(s[i]-'0');
    }
    check(n<=10000000000LL,"amount range");
    return n;
}

static void btc(char (&dest)[13], int64_t n) {
    check(n>=0 && n<=10000000000LL,"total range");
    string amount=to_string(n/100000000)+"."+to_string(100000000+n%100000000).substr(1);
    check(amount.size()<sizeof dest,"display range");
    std::memcpy(dest,amount.c_str(),amount.size()+1);
}

static string p2wpkh(const J& script) {
    string a=script["address"].get_str();
    check(script["type"].get_str()=="witness_v0_keyhash" &&
          a.size()==44 && a.starts_with("bcrt1q") &&
          a.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789")==string::npos,"script");
    return a;
}

template<typename Lookup>
static Review inspect_tx(const J& decoded, const J& trusted, Lookup lookup) {
    const J& tx=decoded["tx"];
    const J& vin=tx["vin"];
    const J& vout=tx["vout"];
    check(decoded["psbt_version"].getInt<int>()==0 && tx["version"].getInt<int>()==2 &&
          tx["locktime"].getInt<int>()==0 && decoded["global_xpubs"].empty() &&
          decoded["proprietary"].empty() && decoded["unknown"].empty(),"global policy");
    check(vin.isArray() && vin.size()==2 && decoded["inputs"].size()==2 &&
          vout.isArray() && vout.size()==3 && decoded["outputs"].size()==3 &&
          trusted["inputs"].size()==2 && trusted["outputs"].size()==3,"counts");
    const string funding=trusted["funding"].get_str();
    const J owner=lookup(funding);
    check(owner["ismine"].isTrue() && owner["ischange"].isFalse(),"funding owner");
    std::set<std::pair<string,int>> seen;
    int64_t total=0;
    for (int i=0;i<2;i++) {
        const J& item=decoded["inputs"][i];
        const J& prev=item["witness_utxo"];
        const J& pin=trusted["inputs"][i];
        string id=vin[i]["txid"].get_str();
        int index=vin[i]["vout"].getInt<int>();
        check(id==pin["txid"].get_str() && index==pin["vout"].getInt<int>() &&
              seen.emplace(id,index).second && vin[i]["sequence"].getInt<int64_t>()==4294967295LL &&
              vin[i]["scriptSig"]["hex"].get_str().empty(),"prevout");
        // No partial signatures, alternate UTXO or coordinator metadata.
        check(item.isObject() && item.size()==1 && item.exists("witness_utxo") &&
              p2wpkh(prev["scriptPubKey"])==funding && sats(prev["amount"])==5000000000LL,
              "input policy");
        total+=sats(prev["amount"]);
    }
    Review review{};
    review.change_index=-1;
    int64_t change=0, sum=0;
    std::set<string> addresses;
    for (int i=0;i<3;i++) {
        const J& output=vout[i];
        const J& pin=trusted["outputs"][i];
        string address=p2wpkh(output["scriptPubKey"]);
        check(output["n"].getInt<int>()==i && decoded["outputs"][i].isObject() &&
              decoded["outputs"][i].empty() && addresses.insert(address).second &&
              address==pin[0].get_str(),"output policy");
        const J info=lookup(address);
        int64_t amount=sats(output["value"]);
        check(amount>0,"zero output");
        if (address==trusted["change"].get_str()) {
            check(info["ismine"].isTrue() && info["ischange"].isTrue() &&
                  review.change_index<0,"unverified change");
            review.change_index=i;
            change=amount;
        } else {
            check(info["ismine"].isFalse() && info["ischange"].isFalse(),"recipient owner");
        }
        sum+=amount;
        std::memcpy(review.address[i],address.c_str(),45);
        btc(review.amount[i],amount);
    }
    check(review.change_index>=0 && sum<total,"change or totals");
    int64_t fee=total-sum;
    check(fee==sats(decoded["fee"]),"fee mismatch");
    check(fee<=10000,"FEE TOO HIGH");
    for (int i=0;i<3;i++)
        check(review.amount[i]==trusted["outputs"][i][1].get_str(),"amount changed");
    review.fee_sat=unsigned(fee);
    btc(review.sent,sum-change);
    btc(review.debit,total-change);
    return review;
}

static void compare_signed(const J& approved, const J& after) {
    check(after["psbt_version"].getInt<int>()==0 &&
          after["tx"].write()==approved["tx"].write() &&
          sats(after["fee"])==sats(approved["fee"]) && after["inputs"].size()==2,
          "signed tx changed");
    for (int i=0;i<2;i++)
        check(after["inputs"][i]["witness_utxo"].write()==approved["inputs"][i]["witness_utxo"].write(),
              "signed UTXO");
}
