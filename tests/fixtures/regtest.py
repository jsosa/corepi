"""Generate one disposable two-input regtest case and a local comparison sheet."""
import argparse
from decimal import Decimal
import json
import os
from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "hardware/cp08"))
from fixture import Node, require, sha
from m0_regtest import RpcError


def prepare(binary, tmp):
    card = Path("Card-B").resolve()
    card.mkdir(mode=0o700)
    backup = card / "wallet.dat"
    with Node(binary, tmp / "creator") as core:
        core.rpc("createwallet", {"wallet_name": "origin", "passphrase": "1234",
                                  "load_on_startup": False})
        funding = core.rpc("getnewaddress", ["", "bech32"], "origin")
        change = core.rpc("getrawchangeaddress", ["bech32"], "origin")
        core.rpc("backupwallet", [str(backup)], "origin")
        core.rpc("createwallet", ["destination"])
        first, second = [core.rpc("getnewaddress", ["", "bech32"], "destination")
                         for _ in range(2)]
        hashes = core.rpc("generatetoaddress", [102, funding])
        coins = core.rpc("listunspent", [101, 999999, [funding]], "origin")
        require(len(coins) == 2, "funding")
        inputs = [{k: c[k] for k in ("txid", "vout")} for c in coins]
        for txin in inputs:
            prev = core.rpc("gettxout", [txin["txid"], txin["vout"]])
            require(prev["value"] == 50 and prev["scriptPubKey"]["address"] == funding
                    and prev["confirmations"] >= 101, "prevout")
        # Intentionally put change in the middle.
        outputs = [(first, "12.34567890"), (change, "80.99990000"), (second, "6.65432110")]
        blank = core.rpc("createpsbt", [inputs, [{a: v} for a, v in outputs], 0, False, 2, 0])
        psbt = core.rpc("utxoupdatepsbt", [blank])
        decoded = core.rpc("decodepsbt", [psbt])
        require(decoded["fee"] == Decimal("0.0001") and decoded["psbt_version"] == 0, "fee")
        require("fee" not in core.rpc("decodepsbt", [blank]), "missing UTXO control")
        try:
            core.rpc("decodepsbt", [psbt[:12]])
        except RpcError as error:
            require(error.code == -22, "decode failure")
        else:
            raise RuntimeError("truncated input accepted")
        blocks = [core.rpc("getblock", [h, 0]) for h in hashes]
    with Node(binary, tmp / "independent") as verifier:
        verifier.rpc("restorewallet", ["signer", str(backup), False])
        for addr in [funding, change, first, second]:
            info = verifier.rpc("getaddressinfo", [addr], "signer")
            require(info["ismine"] == (addr in (funding, change)) and
                    info["ischange"] == (addr == change), "wallet classification")
        verifier.rpc("unloadwallet", ["signer", False])
    data = backup.read_bytes()
    require(0 < len(data) <= 4194304 and len(psbt) <= 8192, "fixture bounds")
    (card / "input.psbt").write_bytes(psbt.encode("ascii"))
    with open("policy.json", "x") as f:
        json.dump(dict(wallet=sha(data), psbt=psbt, inputs=inputs, funding=funding,
                       outputs=outputs, change=change), f)
    with open("blocks.json", "x") as f:
        json.dump(blocks, f)
    with open("review.txt", "x") as f:
        print("CP-10    DISPOSABLE REGTEST ONLY\n", file=f)
        for title, (address, amount) in zip(("Recipient 1", "Wallet change", "Recipient 2"), outputs):
            print(title, amount, "BTC", file=f)
            print(address[:16], address[16:32], address[32:], "", sep="\n", file=f)
        print("2 inputs of 50 BTC each    3 outputs    SIGHASH ALL\n"
              "To recipients    19.00000000 BTC\nFee              0.00010000 BTC (10000 sat)\n"
              "Wallet debit     19.00010000 BTC\nChange           80.99990000 BTC", file=f)
    print("PASS CP10 disposable pair, prevouts, restore, ownership, missing data and malformed control")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--bitcoind", type=Path, required=True)
    args = parser.parse_args()
    os.umask(0o077)
    with tempfile.TemporaryDirectory(prefix="cp10-") as tmp:
        prepare(args.bitcoind.resolve(strict=True), Path(tmp))
