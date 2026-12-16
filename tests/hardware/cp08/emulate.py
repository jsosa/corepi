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
prepare(card, None)
wallet = Path("../Card-B/wallet.dat").read_bytes()
request = Path("../Card-B/input.psbt").read_bytes()
put("wallet.dat", wallet)
put("input.psbt", request)
boot_hash = digest(boot)
insert = ("INSERT CARD B", "change bootcard test.sd raw")
remove = ("REMOVE CARD B", "eject -f bootcard")
start = [("CLEAN BOOT", None), ("REMOVE BOOT SD", remove[1]), insert]


def run(case, tail):
    if not guest("CP08", start + tail, case, 0):
        guest("CP08", start + tail, case, 1)
    if digest(boot) != boot_hash:
        raise RuntimeError("boot changed")


run("valid", [remove, ("SIGNED LOCKED UNLOADED", None), insert, remove, ("PASS", None)])
if get("wallet.dat") != wallet or get("input.psbt") != request or get(".DS_Store") != b"unrelated":
    raise RuntimeError("inputs changed")
Path("export.psbt").write_bytes(get("signed.psbt"))
verify = [sys.executable, str(here / "fixture.py"), "--bitcoind", "host/bin/bitcoind", "--verify"]
subprocess.run(verify + ["boot/export.psbt"], cwd="..", check=True)
if subprocess.run(verify + ["Card-B/input.psbt"], cwd="..", stdout=subprocess.DEVNULL).returncode == 0:
    raise RuntimeError("unsigned accepted")
before = digest(card)
run("reboot", [("FAIL signed exists", None)])
if before != digest(card):
    raise RuntimeError("existing output changed")
put("input.psbt", request[:-1] + bytes([request[-1] ^ 1]))
before = digest(card)
run("changed", [("FAIL wrong pair", None)])
if before != digest(card):
    raise RuntimeError("invalid input changed")
print("CP08 host checks OK")
