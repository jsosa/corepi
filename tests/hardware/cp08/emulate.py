"""Only disposable fixtures. No raw wallet or RPC output in CI."""
from pathlib import Path
import subprocess
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parent / "cp07"))
from emulate import prepare, get, put, guest, digest

boot, card = Path("boot.sd"), Path("test.sd")
with boot.open("wb") as f:
    f.truncate(128 << 20)
prefix = sys.argv[1].split("_")[0] if len(sys.argv)>1 else "CP08"
if sys.argv[1:] in (["CP09"], ["CP10"]):
    for attempt in range(2):
        if guest(prefix, [("FAIL LCD", None)], "no-panel", attempt):
            sys.exit(0)
    raise RuntimeError("no panel test")
prepare(card, None)
wallet = Path("../Card-B/wallet.dat").read_bytes()
request = Path("../Card-B/input.psbt").read_bytes()
put("wallet.dat", wallet)
put("input.psbt", request)
boot_hash = digest(boot)
insert = ("INSERT CARD B", "change bootcard test.sd raw")
remove = ("REMOVE CARD B", "eject -f bootcard")
start = [("CLEAN BOOT", None), ("REMOVE BOOT SD", remove[1]), insert]


def run(case, tail, callback=None):
    if not guest(prefix, start + tail, case, 0, callback):
        guest(prefix, start + tail, case, 1, callback)
    if digest(boot) != boot_hash:
        raise RuntimeError("boot changed")


run("valid", [remove, ("SIGNED LOCKED UNLOADED", None), insert, remove, ("PASS", None)])
if get("wallet.dat") != wallet or get("input.psbt") != request or get(".DS_Store") != b"unrelated":
    raise RuntimeError("inputs changed")
Path("export.psbt").write_bytes(get("signed.psbt"))
verify = [sys.executable, str(here / "fixture.py"), "--bitcoind", "host/bin/bitcoind", "--verify"]
subprocess.run(verify + ["boot/export.psbt"], cwd="..", check=True)
negative = subprocess.run(verify + ["Card-B/input.psbt"], cwd="..", stdout=subprocess.PIPE)
if negative.returncode != 1 or negative.stdout.strip() != b"FAIL CP08 incomplete":
    raise RuntimeError("unsigned accepted")
before = digest(card)
run("reboot", [("FAIL signed exists", None)])
if before != digest(card):
    raise RuntimeError("existing output changed")
prepare(card, None)
put("wallet.dat", wallet)
put("input.psbt", request[:-1] + bytes([request[-1] ^ 1]))
before = digest(card)
run("changed", [("FAIL wrong pair", None)])
if before != digest(card):
    raise RuntimeError("invalid input changed")
put("input.psbt", request)
changed = []


def swap(row):
    if row == prefix + " SIGNED LOCKED UNLOADED":
        put("wallet.dat", wallet[:-1] + bytes([wallet[-1] ^ 1]))
        changed.append(digest(card))


run("swap", [remove, ("SIGNED LOCKED UNLOADED", None), insert, ("FAIL wrong pair", None)], swap)
if changed != [digest(card)]:
    raise RuntimeError("substituted wallet card changed")
print(prefix, "host checks OK")
