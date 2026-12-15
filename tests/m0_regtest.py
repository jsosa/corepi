#!/usr/bin/env python3
"""Disposable M0 host test only. No existing wallets or external RPC endpoints."""
import argparse
import base64
import http.client
import json
import os
from pathlib import Path
import re
import secrets
import socket
import subprocess
import tempfile
import time
from decimal import Decimal
from urllib.parse import quote

VERSION = "32.1"
VERSION_INT = 320100


class Failure(Exception):
    pass


class RpcError(Failure):
    def __init__(self, method, code):
        self.code = code
        super().__init__(f"{method}: RPC error {code}")


def require(condition, message):
    if not condition:
        raise Failure(message)


def parse_response(raw, method):
    try:
        data = json.loads(raw, parse_float=Decimal)
        if not isinstance(data, dict) or data.get("id") != "corepi-m0":
            raise ValueError
        if data.get("error") is not None:
            raise RpcError(method, data["error"]["code"])
        return data["result"]
    except (ValueError, TypeError, KeyError):
        raise Failure(f"{method}: invalid RPC response") from None


def unused_port():
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        return sock.getsockname()[1]


class Node:
    def __init__(self, binary, directory):
        self.binary = binary
        self.directory = directory
        directory.mkdir(mode=0o700)
        (directory / "bitcoin.conf").touch(mode=0o600, exist_ok=False)
        self.cookie = directory / "regtest" / ".cookie"
        self.port = unused_port()
        self.process = None

    def rpc(self, method, params=None, wallet=None):
        # Direct loopback HTTP: no proxies, command-line secrets, or RPC traces.
        auth = base64.b64encode(self.cookie.read_bytes().strip()).decode("ascii")
        body = json.dumps({"jsonrpc": "2.0", "id": "corepi-m0", "method": method,
                           "params": [] if params is None else params})
        path = "/" if wallet is None else "/wallet/" + quote(wallet, safe="")
        conn = http.client.HTTPConnection("127.0.0.1", self.port, timeout=120)
        try:
            conn.request("POST", path, body=body, headers={"Authorization": "Basic " + auth,
                                                          "Content-Type": "application/json"})
            response = conn.getresponse()
            require(response.status in (200, 400, 404, 500), f"{method}: HTTP {response.status}")
            return parse_response(response.read(), method)
        finally:
            conn.close()

    def start(self):
        self.process = subprocess.Popen([
            str(self.binary), "-regtest", f"-datadir={self.directory}", "-conf=bitcoin.conf",
            "-server=1", "-networkactive=0", "-listen=0", "-dnsseed=0", "-discover=0",
            "-maxconnections=0", "-rpcbind=127.0.0.1", "-rpcallowip=127.0.0.1",
            f"-rpcport={self.port}", "-dbcache=16", "-maxmempool=5", "-par=1",
            "-rpcthreads=2", "-keypool=20", "-fallbackfee=0.00002", "-persistmempool=0", "-debuglogfile=0",
            "-printtoconsole=0", "-nosettings", "-walletbroadcast=0",
        ], stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        deadline = time.monotonic() + 120
        while time.monotonic() < deadline:
            require(self.process.poll() is None, "bitcoind exited during startup")
            try:
                if self.rpc("getblockchaininfo")["chain"] == "regtest":
                    break
                raise Failure("unexpected chain")
            except (OSError, RpcError):
                time.sleep(0.25)
        else:
            raise Failure("bitcoind startup timed out")
        self.assert_isolated()
        require(self.rpc("getnetworkinfo")["version"] == VERSION_INT, "unexpected Core version")

    def assert_isolated(self):
        require(self.rpc("getblockchaininfo")["chain"] == "regtest", "not regtest")
        info = self.rpc("getnetworkinfo")
        require(info["networkactive"] is False and self.rpc("getconnectioncount") == 0,
                "P2P networking is not isolated")

    def stop(self):
        if self.process is None:
            return
        if self.process.poll() is None:
            try:
                self.rpc("stop")
            except (Failure, OSError, http.client.HTTPException):
                self.process.terminate()
            try:
                self.process.wait(timeout=30)
            except subprocess.TimeoutExpired:
                self.process.kill()
                self.process.wait(timeout=10)
        self.process = None

    def __enter__(self):
        try:
            self.start()
            return self
        except BaseException:
            self.stop()
            raise

    def __exit__(self, *_):
        self.stop()


def expect_rpc_error(call, code):
    try:
        call()
    except RpcError as exc:
        require(exc.code == code, "unexpected negative-test RPC code")
    else:
        raise Failure("negative test unexpectedly succeeded")


def public_imports(node, wallet):
    # listdescriptors(false) is the only descriptor export used by this harness.
    entries = node.rpc("listdescriptors", [False], wallet)["descriptors"]
    selected = []
    for item in entries:
        if item["active"] and item["desc"].startswith("wpkh("):
            require(node.rpc("getdescriptorinfo", [item["desc"]])["hasprivatekeys"] is False,
                    "descriptor contains private keys")
            selected.append({"desc": item["desc"], "timestamp": 0, "active": True,
                             "internal": item["internal"], "range": item["range"],
                             "next_index": item.get("next_index", item.get("next", 0))})
    require(len(selected) == 2 and {i["internal"] for i in selected} == {True, False},
            "expected exactly two active native SegWit descriptors")
    return selected


def check_fixture(decoded, prevout, recipient, change, input_amount):
    """Restricted one-input P2WPKH fixture check, NOT general PSBT policy."""
    require(decoded.get("psbt_version") == 0, "expected PSBT v0")
    tx = decoded["tx"]
    require(len(tx["vin"]) == len(decoded["inputs"]) == 1, "unexpected input count")
    vin = tx["vin"][0]
    require((vin["txid"], vin["vout"]) == prevout, "unexpected prevout")
    inp = decoded["inputs"][0]
    require(inp.get("sighash", "ALL") == "ALL", "unexpected sighash")
    require("final_scriptwitness" not in inp and not inp.get("partial_signatures"),
            "unexpected existing signature")
    require(inp.get("witness_utxo", {}).get("amount") == input_amount, "missing or wrong UTXO amount")
    outputs = tx["vout"]
    require(len(outputs) == 2, "unexpected output count")
    amounts = {o["scriptPubKey"]["address"]: o["value"] for o in outputs}
    require(recipient != change and set(amounts) == {recipient, change}, "unexpected output address")
    require(amounts[recipient] == Decimal("1"), "unexpected recipient amount")
    fee = decoded.get("fee")
    require(isinstance(fee, Decimal) and Decimal("0") < fee <= Decimal("0.0001"), "unexpected fee")
    require(sum(amounts.values()) + fee == input_amount, "amounts do not balance")
    return tx


def run(binary, root):
    passphrase = secrets.token_urlsafe(32)  # disposable test password, never printed
    backup = root / "encrypted-backup.dat"
    with Node(binary, root / "creator") as creator:
        creator.rpc("createwallet", {"wallet_name": "origin", "passphrase": passphrase,
                                     "load_on_startup": False})
        recipient_funding = creator.rpc("getnewaddress", ["", "bech32"], "origin")
        descriptors = public_imports(creator, "origin")
        creator.rpc("backupwallet", [str(backup)], "origin")
        require(backup.is_file(), "backup missing")
    print("PASS creator: encrypted wallet backup and public descriptors", flush=True)

    with Node(binary, root / "coordinator") as coordinator, Node(binary, root / "signer") as signer:
        signer.rpc("restorewallet", ["signer", str(backup), False])
        info = signer.rpc("getwalletinfo", wallet="signer")
        require(info["private_keys_enabled"] and info.get("unlocked_until") == 0, "restored wallet not locked")
        require(signer.rpc("getaddressinfo", [recipient_funding], "signer")["ismine"], "restore ownership mismatch")
        require(signer.rpc("getblockcount") == 0, "signer unexpectedly has chain history")
        coordinator.rpc("createwallet", {"wallet_name": "watch", "disable_private_keys": True, "blank": True})
        imported = coordinator.rpc("importdescriptors", [descriptors], "watch")
        require(all(i["success"] for i in imported), "public descriptor import failed")
        require(not coordinator.rpc("getwalletinfo", wallet="watch")["private_keys_enabled"], "watch wallet has keys")
        coordinator.rpc("createwallet", {"wallet_name": "miner"})
        mine_address = coordinator.rpc("getnewaddress", ["", "bech32"], "miner")
        coordinator.rpc("generatetoaddress", [101, mine_address])
        funding_txid = coordinator.rpc("sendtoaddress", [recipient_funding, 2], "miner")
        # walletbroadcast is disabled on all nodes; explicitly submit the fixture only.
        funding_hex = coordinator.rpc("gettransaction", [funding_txid], "miner")["hex"]
        require(coordinator.rpc("sendrawtransaction", [funding_hex]) == funding_txid, "funding submission failed")
        coordinator.rpc("generatetoaddress", [1, mine_address])
        utxos = coordinator.rpc("listunspent", [1, 9999999, [recipient_funding]], "watch")
        require(len(utxos) == 1 and utxos[0]["txid"] == funding_txid, "unexpected funding UTXO")
        utxo = utxos[0]
        recipient = coordinator.rpc("getnewaddress", ["", "bech32"], "miner")
        change = coordinator.rpc("getrawchangeaddress", ["bech32"], "watch")
        change_info = signer.rpc("getaddressinfo", [change], "signer")
        require(change_info["ismine"] and change_info["ischange"], "change not owned by signer")
        require(not signer.rpc("getaddressinfo", [recipient], "signer")["ismine"], "recipient unexpectedly owned")
        # Explicit inputs and change for this narrow fixture. No external wallet or supplied PSBT.
        # Core 32 defaults to v2. Only v0 exposes the unsigned tx for comparison.
        funded = coordinator.rpc("walletcreatefundedpsbt", {
            "inputs": [{"txid": utxo["txid"], "vout": utxo["vout"]}],
            "outputs": [{recipient: 1}], "options": {"add_inputs": False, "changeAddress": change,
                                                         "fee_rate": 2}, "bip32derivs": True, "psbt_version": 0}, "watch")
        psbt = funded["psbt"]
        approved = check_fixture(signer.rpc("decodepsbt", [psbt]), (utxo["txid"], utxo["vout"]),
                                 recipient, change, utxo["amount"])
        print("PASS fixture: watch-only funding, restore, change and fee checks", flush=True)
        expect_rpc_error(lambda: signer.rpc("walletpassphrase", [passphrase + "wrong", 60], "signer"), -14)
        require(signer.rpc("getwalletinfo", wallet="signer")["unlocked_until"] == 0, "wrong passphrase unlocked wallet")
        try:
            locked = signer.rpc("walletprocesspsbt", [psbt, True, "ALL", True, False], "signer")
            require(not locked["complete"], "locked wallet signed")
            decoded_locked = signer.rpc("decodepsbt", [locked["psbt"]])
            require(not any(i.get("partial_signatures") or i.get("final_scriptwitness") for i in decoded_locked["inputs"]),
                    "locked wallet returned signature")
        except RpcError as exc:
            require(exc.code == -13, "unexpected locked-wallet error")
        expect_rpc_error(lambda: signer.rpc("decodepsbt", ["not-a-psbt"]), -22)
        print("PASS negative tests: wrong passphrase, locked signing, malformed PSBT", flush=True)
        signer.assert_isolated()
        signer.rpc("walletpassphrase", [passphrase, 60], "signer")
        try:
            signed = signer.rpc("walletprocesspsbt", [psbt, True, "ALL", True, True], "signer")
        finally:
            signer.rpc("walletlock", wallet="signer")
        require(signed["complete"], "signing incomplete")
        require(signer.rpc("getwalletinfo", wallet="signer")["unlocked_until"] == 0, "wallet not relocked")
        require(signer.rpc("decodepsbt", [signed["psbt"]])["tx"] == approved, "unsigned transaction changed")
        final = coordinator.rpc("finalizepsbt", [signed["psbt"]])
        require(final["complete"], "finalization incomplete")
        require(coordinator.rpc("testmempoolaccept", [[final["hex"]]])[0]["allowed"], "independent node rejected signature/transaction")
        coordinator.assert_isolated()
        signer.assert_isolated()
        require(signer.rpc("getblockcount") == 0, "signer chain history changed")
        # Intentional broadcast only to the isolated regtest coordinator's own mempool.
        txid = coordinator.rpc("sendrawtransaction", [final["hex"]])
        require(txid in coordinator.rpc("getrawmempool"), "transaction not accepted into regtest mempool")
        signer.rpc("unloadwallet", ["signer", False])
        print("PASS signing: native Core signature, lock, independent regtest verification", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bitcoind", required=True, type=Path, help="verified Bitcoin Core 32.1 executable")
    parser.add_argument("--tmp-root", type=Path, help="optional parent for disposable test directories (e.g. /dev/shm)")
    args = parser.parse_args()
    os.umask(0o077)
    try:
        binary = args.bitcoind.resolve(strict=True)
        require(binary.is_file() and os.access(binary, os.X_OK), "bitcoind not executable")
        with tempfile.TemporaryDirectory(prefix="corepi-m0-", dir=args.tmp_root) as tmp:
            version = subprocess.check_output(
                [str(binary), "-regtest", f"-datadir={tmp}", "--version"],
                stderr=subprocess.DEVNULL, timeout=10).decode()
            require(re.search(r"\bv32\.1(?:\.0)?(?:\s|$)", version.splitlines()[0]) is not None, "expected Bitcoin Core 32.1")
            run(binary, Path(tmp))
    except (Failure, OSError, subprocess.SubprocessError, http.client.HTTPException, KeyError, TypeError, ValueError) as exc:
        # Avoid printing arbitrary RPC data, paths, cookies or secrets.
        message = str(exc) if isinstance(exc, Failure) else type(exc).__name__
        print(f"FAIL/BLOCKED: {message}", flush=True)
        return 1
    print("PASS M0 host integration (regtest only)", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
