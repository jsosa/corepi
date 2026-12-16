"""Exercise the real PID 1 with QEMU media changes and byte-level readback."""
import hashlib
from fixture import RECEIPT, REQUEST, WALLET
import struct
from pathlib import Path
import subprocess
import time


def digest(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").digest()


VOLUME = "test.sd@@1048576"


def put(name, data):
    subprocess.run(["mcopy", "-o", "-i", VOLUME, "-", "::/" + name], input=data, check=True)


def get(name):
    return subprocess.check_output(["mtype", "-i", VOLUME, "::/" + name])


def prepare(test, bad):
    # The MBR and FAT32 disk exist only inside QEMU tests.
    with test.open("wb") as f:
        f.truncate(128 << 20)
        f.seek(446)
        f.write(struct.pack("<B3sB3sII", 0, bytes(3), 12, bytes([63,32,127]), 2048, 260096))
        f.seek(510)
        f.write(b"\x55\xaa")
    subprocess.run(["mformat", "-i", VOLUME, "-F", "-h", "64", "-s", "32",
                    "-H", "2048", "-T", "260096", "::"], check=True)
    put("wallet.dat", WALLET if bad != "wallet" else WALLET[:-1] + b"x")
    put("input.psbt", REQUEST if bad != "request" else REQUEST[:-1] + b"x")
    put(".DS_Store", b"unrelated")
    if bad == "occupied":
        put("cp07.ok", b"preserve")
    if bad == "boot":
        put("kernel.img", b"boot marker")


def run(bad, attempt):
    print("Case", bad or "valid", flush=True)
    boot, test = Path("boot.sd"), Path("test.sd")
    with boot.open("wb") as f:
        f.truncate(128 << 20)
    prepare(test, bad)
    before = digest(boot), digest(test)
    failures = {"wallet": "FAIL wallet.dat", "request": "FAIL input.psbt",
                "occupied": "FAIL CP07.OK exists", "boot": "FAIL boot files",
                "substitution": "FAIL receipt bytes"}
    events = [("REMOVE BOOT SD", "eject -f bootcard")]
    for i in (1, 2):
        events.append(("INSERT CARD B", "change bootcard test.sd raw"))
        if bad and (bad != "substitution" or i == 2):
            events.append((failures[bad], None))
            break
        events.extend([("REMOVE CARD B", "eject -f bootcard"), (f"round {i} OK", None)])
    if not bad:
        events.append(("PASS", None))
    def on_event(row):
        nonlocal before
        if row == "CP07 round 1 OK" and bad == "substitution":
            put("CP07.OK", b"x" * len(RECEIPT))
            before = before[0], digest(test)

    if not guest("CP07", events, bad, attempt, on_event):
        return False
    if digest(boot) != before[0] or (bad and digest(test) != before[1]):
        raise RuntimeError("unexpected media change")
    if not bad:
        if (get("wallet.dat"), get("input.psbt"), get("CP07.OK"), get(".DS_Store")) != (
                WALLET, REQUEST, RECEIPT, b"unrelated"):
            raise RuntimeError("unexpected file content")
        with test.open("rb") as f, Path("volume.fat").open("wb") as volume:
            f.seek(1048576)
            volume.write(f.read())
        subprocess.run(["fsck.fat", "-n", "volume.fat"], check=True)
    print("CP07 host checks OK")
    return True


def guest(prefix, events, bad, attempt, on_event=None):
    log = Path(f"serial-{bad}-{attempt}.log")
    cmd = ["qemu-system-arm", "-M", "raspi0", "-display", "none", "-serial", "file:" + str(log),
           "-monitor", "stdio", "-kernel", "kernel.img", "-dtb", "emulated.dtb",
           "-initrd", "probe.gz", "-append", "console=ttyAMA0,115200 rdinit=/init panic=0",
           "-drive", "file=boot.sd,format=raw,if=sd,id=bootcard"]
    with open("monitor.log", "wb") as monitor:
        proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=monitor, stderr=monitor)
        try:
            seen = 0
            deadline = time.monotonic() + 180
            while seen < len(events):
                time.sleep(0.3)
                text = log.read_text(errors="replace") if log.exists() else ""
                if proc.poll() is not None or "Kernel panic" in text or "Internal error:" in text:
                    raise RuntimeError("guest failed")
                if time.monotonic() > deadline:
                    if not seen and not text.strip() and not attempt:
                        print("No serial output before boot deadline. Retrying once.", flush=True)
                        return False
                    raise RuntimeError(f"timeout after {seen} events, {len(text)} serial bytes")
                # Console and direct UART both report each event.
                rows = []
                for row in text.splitlines():
                    if row.startswith(prefix + " ") and not row.startswith(prefix + " Linux"):
                        if not rows or rows[-1] != row:
                            rows.append(row)
                for row in rows[seen:]:
                    print(row, flush=True)
                    expected, action = events[seen]
                    if row != prefix + " " + expected:
                        raise RuntimeError("expected " + expected)
                    if on_event:
                        on_event(row)
                    if action:
                        proc.stdin.write((action + "\n").encode())
                        proc.stdin.flush()
                    seen += 1
                    deadline = time.monotonic() + 90
        except Exception:
            print(Path("monitor.log").read_text(errors="replace")[-600:])
            print("\n".join(s for s in text.splitlines() if "mmc" in s or "FAT" in s)[-1200:])
            raise
        finally:
            proc.terminate()
            proc.wait(timeout=10)
    return True


if __name__ == "__main__":
    for case in (None, "wallet", "request", "occupied", "boot", "substitution"):
        if not run(case, 0):
            run(case, 1)
