// CP-05 only. No wallet, transaction, or endpoint supplied by the operator.
#include "rpc.hpp"

static void run(const char* binary,const string& root) {
    check(isolation_ok(),"isolation");
    const long oom=sample("/proc/vmstat","oom_kill ");
    check(oom>=0,"OOM counter");
    Node verifier(root+"/verify",19443), signer(root+"/sign",19444);
    display(1," STARTING NODES");
    verifier.start(binary);
    signer.start(binary);
    unsigned char bytes[32];
    check(getentropy(bytes,sizeof bytes)==0,"entropy");
    string password;
    for (auto b : bytes) {
        password+="0123456789abcdef"[b>>4];
        password+="0123456789abcdef"[b&15];
    }
    display(1," ENCRYPTING");
    verifier.rpc("createwallet",object({{"wallet_name","origin"},{"passphrase",password},
                                         {"load_on_startup",false}}));
    const string funding=verifier.rpc("getnewaddress",array({"","bech32"}),"origin").get_str();
    const string backup=root+"/disposable.dat";
    verifier.rpc("backupwallet",array({backup}),"origin");
    // An unrelated disposable wallet supplies the sole recipient. No change.
    verifier.rpc("createwallet",array({"recipient"}));
    const string recipient=verifier.rpc("getnewaddress",array({"","bech32"}),"recipient").get_str();
    display(1," MINING REGTEST");
    verifier.rpc("generatetoaddress",array({150,funding}));
    J coins=verifier.rpc("listunspent",array({101,999999,array({funding})}),"origin");
    check(coins.size()==50,"maturity");
    verifier.rpc("unloadwallet",array({"origin",false}));
    display(1," RESTORING");
    auto start=Clock::now();
    signer.rpc("restorewallet",array({"signer",backup,false}));
    int restore=elapsed(start);
    locked(signer);
    check(signer.rpc("getaddressinfo",array({funding}),"signer")["ismine"].isTrue() &&
          signer.rpc("getaddressinfo",array({recipient}),"signer")["ismine"].isFalse(),"ownership");
    reject(signer,"walletpassphrase",array({password+"x",60}),-14);
    locked(signer);
    reject(signer,"decodepsbt",array({"invalid"}),-22);
    printf("CP05 restore_ms=%d\n",restore);
    display(2,(" RESTORE "+to_string(restore)+" MS").c_str());
    display(3," N   UNLOCK  SIGN MS");
    display(7," N   PEAK  AVAIL KIB");
    int row=0;
    for (int n : {1,10,50}) {
        display(1,(" TEST "+to_string(n)+" INPUTS").c_str());
        J inputs(J::VARR);
        for (int i=0;i<n;++i) {
            check(coins[i]["amount"].getValStr()=="50.00000000","coin value");
            inputs.push_back(object({{"txid",coins[i]["txid"]},{"vout",coins[i]["vout"]}}));
        }
        const string amount=to_string(50*n-1)+".99990000";
        J blank=verifier.rpc("createpsbt",array({inputs,array({object({{recipient,amount}})}),0,false,2,0}));
        J psbt=verifier.rpc("utxoupdatepsbt",array({blank}));
        J approved=approve(signer.rpc("decodepsbt",array({psbt})),inputs,funding,recipient,amount);
        locked(signer);
        J params=array({psbt,true,"ALL",true,true});
        reject(signer,"walletprocesspsbt",params,-13);
        signer.verify();
        start=Clock::now();
        signer.rpc("walletpassphrase",array({password,60}),"signer");
        int unlock=elapsed(start);
        start=Clock::now();
        J signed_psbt;
        try { signed_psbt=signer.rpc("walletprocesspsbt",params,"signer"); }
        catch (...) { signer.rpc("walletlock",array({}),"signer"); throw; }
        int signing=elapsed(start);
        signer.rpc("walletlock",array({}),"signer");
        locked(signer);
        long peak=sample(("/proc/"+to_string(signer.pid)+"/status").c_str(),"VmHWM:");
        long avail=sample("/proc/meminfo","MemAvailable:");
        check(peak>0 && avail>0,"memory sample");
        check(signed_psbt["complete"].isTrue() &&
              signer.rpc("decodepsbt",array({signed_psbt["psbt"]}))["tx"].write()==approved.write(),
              "signature or tx");
        J final=verifier.rpc("finalizepsbt",array({signed_psbt["psbt"]}));
        check(final["complete"].isTrue(),"finalize");
        J verdict=verifier.rpc("testmempoolaccept",array({array({final["hex"]})}));
        check(verdict[0]["allowed"].isTrue() && verdict[0]["txid"].get_str()==approved["txid"].get_str()
              && verifier.rpc("getrawmempool").empty(),"verify");
        printf("CP05 inputs=%d unlock_ms=%d sign_ms=%d hwm_kib=%ld available_kib=%ld verified\n",
               n,unlock,signing,peak,avail);
        char text[48];
        snprintf(text,sizeof text,"%2d %7d %7d",n,unlock,signing);
        display(4+row,text);
        snprintf(text,sizeof text,"%2d %7ld %7ld",n,peak,avail);
        display(8+row,text);
        ++row;
    }
    signer.verify();
    verifier.verify();
    check(signer.rpc("getblockcount").getInt<int>()==0,"signer height");
    signer.rpc("unloadwallet",array({"signer",false}));
    check(signer.stop() && verifier.stop(),"shutdown");
    check(sample("/proc/vmstat","oom_kill ")==oom && isolation_ok(),"OOM or isolation");
    display(11," LOCK OK  NO OOM");
}

extern "C" int benchmark(const char* binary,const char* root) {
    signal(SIGPIPE,SIG_IGN);
    setbuf(stdout,nullptr);
    try { run(binary,root); return 0; }
    catch (const RpcError& e) {
        printf("CP05 error method=%s code=%d\n",e.method,e.code);
        display(11,e.method);
    }
    catch (const char* reason) { printf("CP05 error %s\n",reason); display(11,reason); }
    catch (...) { puts("CP05 error runtime"); display(11,"RUNTIME"); }
    return 1;
}
