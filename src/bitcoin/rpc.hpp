#pragma once
#include <univalue.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#ifdef __APPLE__
#include <sys/random.h>
#endif
#include <chrono>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>

using J = UniValue;
using std::string;
using std::to_string;
using Clock = std::chrono::steady_clock;

extern "C" long sample(const char* path, const char* key);
extern "C" void display(int row, const char* text);
extern "C" int isolation_ok();

static void check(bool ok, const char* reason) {
    if (!ok) throw reason;
}

static int elapsed(Clock::time_point start) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-start).count();
}

static J array(std::initializer_list<J> fields) {
    J a(J::VARR);
    for (const auto& v : fields) a.push_back(v);
    return a;
}

static J object(std::initializer_list<std::pair<string,J>> fields) {
    J o(J::VOBJ);
    for (const auto& [key,value] : fields) o.pushKV(key,value);
    return o;
}

// HTTP Basic encoding for Core's local cookie only.
static string authorization(const string& cookie) {
    constexpr char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    string encoded;
    unsigned buffer=0, bits=0;
    for (unsigned char c : cookie) {
        buffer = (buffer<<8) | c;
        bits += 8;
        while (bits>=6) {
            bits -= 6;
            encoded += chars[(buffer>>bits)&63];
        }
    }
    if (bits) encoded += chars[(buffer<<(6-bits))&63];
    while (encoded.size()%4) encoded += '=';
    return encoded;
}

struct RpcError { const char* method; int code; };
struct Starting {};
struct Socket {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    ~Socket() { if (fd>=0) close(fd); }
};

struct Node {
    string dir;
    int port;
    pid_t pid = -1;
    Node(string path, int p):dir(path),port(p) {}

    bool stop() {
        if (pid<=0) return true;
        kill(pid,SIGTERM);
        for (int i=0; i<300; ++i) {
            int status;
            if (waitpid(pid,&status,WNOHANG)==pid) {
                pid=-1;
                return status==0;
            }
            usleep(100000);
        }
        kill(pid,SIGKILL);
        waitpid(pid,nullptr,0);
        pid=-1;
        return false;
    }
    ~Node() { stop(); }

    J rpc(const char* method, J args=array({}), string wallet="") const {
        std::ifstream in(dir+"/regtest/.cookie");
        string cookie;
        if (!std::getline(in,cookie) || cookie.empty()) throw Starting{};
        Socket sock;
        const int fd=sock.fd;
        timeval limit{120,0};
        check(fd>=0 && !setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&limit,sizeof limit) &&
              !setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&limit,sizeof limit),"socket");
        sockaddr_in address{};
        address.sin_family=AF_INET;
        address.sin_port=htons(port);
        address.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
        if (connect(fd,reinterpret_cast<sockaddr*>(&address),sizeof address)) throw Starting{};
        string body=object({{"jsonrpc","2.0"},{"id",5},{"method",method},{"params",args}}).write();
        string path=wallet.empty()?"/":"/wallet/"+wallet;
        string request="POST "+path+" HTTP/1.1\r\nHost: 127.0.0.1\r\nConnection: close\r\n"
            "Content-Type: application/json\r\nAuthorization: Basic "+authorization(cookie)+
            "\r\nContent-Length: "+to_string(body.size())+"\r\n\r\n"+body;
        for (size_t offset=0; offset<request.size();) {
            auto count=send(fd,request.data()+offset,request.size()-offset,0);
            check(count>0,"send");
            offset+=count;
        }
        string response;
        char chunk[8192];
        for (;;) {
            auto n=recv(fd,chunk,sizeof chunk,0);
            check(n>=0 && response.size()<4*1024*1024,"receive");
            if (!n) break;
            response.append(chunk,n);
        }
        size_t sep=response.find("\r\n\r\n");
        J reply;
        check(sep!=string::npos && reply.read(response.substr(sep+4)) &&
              reply["id"].getInt<int>()==5,"bad reply");
        if (!reply["error"].isNull()) throw RpcError{method,reply["error"]["code"].getInt<int>()};
        check(response.starts_with("HTTP/1.1 200 ") && reply.exists("result"),"rpc status");
        return reply["result"];
    }

    void verify() const {
        J info=rpc("getnetworkinfo");
        check(info["version"].getInt<int>()==320100 && info["networkactive"].isFalse() &&
              info["connections"].getInt<int>()==0 &&
              rpc("getblockchaininfo")["chain"].get_str()=="regtest" && isolation_ok(),"isolation");
    }

    void start(const char* binary) {
        check(!mkdir(dir.c_str(),0700),"fresh directory");
        string data="-datadir="+dir, endpoint="-rpcport="+to_string(port);
        pid=fork();
        check(pid>=0,"fork");
        if (!pid) {
            int fd=open("/dev/null",O_RDWR);
            if (fd<0) _exit(126);
            for (int i=0;i<3;++i) if (dup2(fd,i)<0) _exit(126);
            execl(binary,"bitcoind","-regtest",data.c_str(),endpoint.c_str(),"-server=1",
                  "-rpcbind=127.0.0.1","-rpcallowip=127.0.0.1","-listen=0","-discover=0",
                  "-networkactive=0","-maxconnections=0","-dnsseed=0","-persistmempool=0",
                  "-debuglogfile=0","-printtoconsole=0","-nosettings","-walletbroadcast=0",
                  "-dbcache=16","-maxmempool=5","-par=1","-rpcthreads=2","-keypool=10",nullptr);
            _exit(127);
        }
        auto start=Clock::now();
        while (elapsed(start)<120000) {
            if (waitpid(pid,nullptr,WNOHANG)==pid) {
                pid=-1;
                throw "Core exited";
            }
            try { verify(); return; }
            catch (const Starting&) {}
            catch (const RpcError& err) { if (err.code!=-28) throw; }
            usleep(200000);
        }
        throw "Core timeout";
    }
};

[[maybe_unused]] static void reject(const Node& signer,const char* method,J params,int code) {
    try { signer.rpc(method,params,"signer"); }
    catch (const RpcError& err) { if (err.code==code) return; throw; }
    throw "negative test";
}

[[maybe_unused]] static void locked(const Node& signer) {
    J info=signer.rpc("getwalletinfo",array({}),"signer");
    check(info["private_keys_enabled"].isTrue() && info["unlocked_until"].getInt<int>()==0,"lock state");
}

[[maybe_unused]] static J approve(const J& decoded, const J& inputs, const string& funding,
                 const string& recipient, const string& amount) {
    const J& tx=decoded["tx"];
    check(decoded["psbt_version"].getInt<int>()==0 && tx["vin"].size()==inputs.size() &&
          decoded["inputs"].size()==inputs.size() && tx["vout"].size()==1 &&
          tx["vout"][0]["scriptPubKey"]["address"].get_str()==recipient &&
          tx["vout"][0]["value"].getValStr()==amount &&
          decoded["fee"].getValStr()=="0.00010000","outputs or fee");
    std::set<string> seen;
    for (size_t i=0;i<inputs.size();++i) {
        const J& vin=tx["vin"][i];
        const J& item=decoded["inputs"][i];
        const J& prev=item["witness_utxo"];
        check(vin["txid"].get_str()==inputs[i]["txid"].get_str() &&
              vin["vout"].getInt<int>()==inputs[i]["vout"].getInt<int>() &&
              seen.insert(inputs[i].write()).second &&
              prev["amount"].getValStr()=="50.00000000" &&
              prev["scriptPubKey"]["address"].get_str()==funding &&
              (!item.exists("sighash") || item["sighash"].get_str()=="ALL") &&
              !item.exists("partial_signatures") && !item.exists("final_scriptwitness") &&
              !item.exists("final_scriptSig"),"input policy");
    }
    return tx;
}
