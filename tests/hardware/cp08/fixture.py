"""Disposable CP-08 regtest only. Run in a new local build directory."""
import argparse
from decimal import Decimal
import hashlib
import json
import os
from pathlib import Path
import stat
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from m0_regtest import Node, require, Failure

# Public, intentionally insecure label for this throwaway test only.
LABEL = "CP08 disposable regtest only"


def sha(data):
    return hashlib.sha256(data).hexdigest()


def prepare(binary, tmp, label=LABEL):
    card = Path("Card-B").resolve()
    card.mkdir(mode=0o700)
    backup = card / "wallet.dat"
    with Node(binary, tmp / "creator") as core:
        core.rpc("createwallet", {"wallet_name": "origin", "passphrase": label,
                                  "load_on_startup": False})
        funding = core.rpc("getnewaddress", ["", "bech32"], "origin")
        core.rpc("backupwallet", [str(backup)], "origin")
        core.rpc("createwallet", ["destination"])
        dest = core.rpc("getnewaddress", ["", "bech32"], "destination")
        hashes = core.rpc("generatetoaddress", [101, funding])
        coins = core.rpc("listunspent", [101, 999999, [funding]], "origin")
        require(len(coins) == 1 and coins[0]["amount"] == 50, "funding")
        inputs = [{k: coins[0][k] for k in ("txid", "vout")}]
        blank = core.rpc("createpsbt", [inputs, [{dest: "49.99990000"}], 0, False, 2, 0])
        psbt = core.rpc("utxoupdatepsbt", [blank])
        decoded = core.rpc("decodepsbt", [psbt])
        require(decoded["psbt_version"] == 0 and decoded["fee"] == Decimal("0.0001")
                and decoded["inputs"][0]["witness_utxo"]["scriptPubKey"]["address"] == funding
                and decoded["tx"]["vout"][0]["scriptPubKey"]["address"] == dest, "fixture")
        blocks = [core.rpc("getblock", [h, 0]) for h in hashes]
    data = backup.read_bytes()
    require(0 < len(data) <= 4194304 and len(psbt) <= 8192, "fixture bounds")
    (card / "input.psbt").write_bytes(psbt.encode("ascii"))
    # The Pi gets only the digest of the backup and the public transaction policy.
    with open("policy.json", "x") as f:
        json.dump(dict(wallet=sha(data), psbt=psbt, inputs=inputs, funding=funding,
                       recipient=dest), f)
    with open("blocks.json", "x") as f:
        json.dump(blocks, f)
    print("PASS isolated fixture, encrypted backup, 101 blocks, PSBT v0")


def read_signed(path):
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
    with os.fdopen(fd, "rb") as f:
        require(stat.S_ISREG(os.fstat(fd).st_mode), "result type")
        raw = f.read(16385)
    require(0 < len(raw) <= 16384, "result size")
    return raw.decode("ascii")


def verify(binary, tmp, path):
    policy = json.loads(Path("policy.json").read_text())
    blocks = json.loads(Path("blocks.json").read_text())
    height = 102 if "outputs" in policy else 101
    require(len(blocks) == height, "block count")
    signed = read_signed(path)
    with Node(binary, tmp / "independent") as core:
        for block in blocks:
            require(core.rpc("submitblock", [block]) is None, "block replay")
        require(core.rpc("getblockcount") == height and not core.rpc("listwallets"), "verifier")
        original = core.rpc("decodepsbt", [policy["psbt"]])
        result = core.rpc("decodepsbt", [signed])
        require(result["psbt_version"] == 0 and result["tx"] == original["tx"], "tx changed")
        final = core.rpc("finalizepsbt", [signed])
        require(final["complete"], "incomplete")
        tx = core.rpc("decoderawtransaction", [final["hex"]])
        require(tx["txid"] == original["tx"]["txid"], "final tx changed")
        verdict = core.rpc("testmempoolaccept", [[final["hex"]]])[0]
        require(verdict["allowed"] and verdict["fees"]["base"] == Decimal("0.0001")
                and not core.rpc("getrawmempool"), "signature or fee")
        core.assert_isolated()
    print("PASS", "CP10" if height == 102 else "CP08", "independent acceptance, fee 10000 sat, no broadcast")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bitcoind", type=Path, required=True)
    parser.add_argument("--verify", type=Path)
    args = parser.parse_args()
    os.umask(0o077)
    try:
        binary = args.bitcoind.resolve(strict=True)
        with tempfile.TemporaryDirectory(prefix="cp08-") as temp:
            if args.verify is None:
                prepare(binary, Path(temp))
            else:
                verify(binary, Path(temp), args.verify)
    except Exception as exc:
        print("FAIL CP08", str(exc) if isinstance(exc, Failure) else type(exc).__name__)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
