"""Host recovery drill. No existing wallet, card, policy or RPC endpoint accepted."""
import argparse
import json
import os
from pathlib import Path
import shutil
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "cp10"))
from prepare import prepare
from fixture import Node, require, sha, verify
from m0_regtest import RpcError, expect_rpc_error


def drill(binary, root):
    # Discard the original Card B and creator nodes before recovery.
    backup = root / "backup.dat"
    with tempfile.TemporaryDirectory(dir=root) as origin:
        try:
            os.chdir(origin)
            prepare(binary, Path(origin))
            shutil.copyfile("Card-B/wallet.dat", backup)
            for name in ("policy.json", "blocks.json"):
                shutil.copyfile(name, root / name)
        finally:
            os.chdir(root)
    policy = json.loads(Path("policy.json").read_text())
    require(sha(backup.read_bytes()) == policy["wallet"], "backup identity")
    blocks = json.loads(Path("blocks.json").read_text())
    with Node(binary, root / "recovery") as node:
        require(not node.rpc("listwallets") and not node.rpc("listwalletdir")["wallets"], "fresh node")
        for block in blocks:
            require(node.rpc("submitblock", [block]) is None, "block replay")
        node.rpc("restorewallet", ["recovered", str(backup), False])

        def wallet(method, params=None):
            return node.rpc(method, params, "recovered")

        # Rely on the restore scan. An explicit rescan on this locked wallet
        # returned -13. Keep the wallet locked until the signing check.
        require(node.rpc("getblockcount") == 102, "chain height")
        coins = wallet("listunspent", [101, 999999, [policy["funding"]]])
        require(len(coins) == 2 and all(c["amount"] == 50 and c["spendable"] for c in coins)
                and {(c["txid"], c["vout"]) for c in coins}
                == {(c["txid"], c["vout"]) for c in policy["inputs"]}, "recovered coins")
        info = wallet("getaddressinfo", [policy["change"]])
        require(info["ismine"] and info["ischange"], "recovered change")
        params = [policy["psbt"], True, "ALL", True, True]
        require(wallet("getwalletinfo")["unlocked_until"] == 0, "initial lock")
        expect_rpc_error(lambda: wallet("walletpassphrase", ["wrong", 10]), -14)
        expect_rpc_error(lambda: wallet("walletprocesspsbt", params), -13)
        # Public disposable fixture only, never prompt for a credential.
        wallet("walletpassphrase", ["1234", 10])
        try:
            signed = wallet("walletprocesspsbt", params)
        finally:
            wallet("walletlock")
        require(wallet("getwalletinfo")["unlocked_until"] == 0 and signed["complete"], "relock")
        node.rpc("unloadwallet", ["recovered", False])
        require(not node.rpc("listwallets") and not node.rpc("getrawmempool"), "cleanup")
        node.assert_isolated()
    require(sha(backup.read_bytes()) == policy["wallet"], "backup changed")
    output = root / "signed.psbt"
    output.write_text(signed["psbt"], encoding="ascii")
    verify(binary, root, output)
    print("PASS CP12 restore, chain replay, two coins, change, wrong code, locked refusal, relock, unload")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bitcoind", type=Path, required=True)
    binary = parser.parse_args().bitcoind.resolve(strict=True)
    os.umask(0o077)
    cwd = Path.cwd()
    with tempfile.TemporaryDirectory(prefix="cp12-") as folder:
        try:
            os.chdir(folder)
            drill(binary, Path.cwd())
        finally:
            os.chdir(cwd)


if __name__ == "__main__":
    try:
        main()
    except RpcError as exc:
        sys.exit(f"FAIL CP12 {exc}")
    except Exception as exc:
        sys.exit("FAIL CP12 " + type(exc).__name__)
