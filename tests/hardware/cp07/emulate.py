"""Exercise the real PID 1 with QEMU media changes and byte-level readback."""
import hashlib
from fixture import OUTPUT, RECEIPT, START
from pathlib import Path
import subprocess
import time


def digest(path):
    with open(path, "rb") as f:
        return hashlib.file_digest(f, "sha256").digest()


def run(bad):
    print("Case", bad or "valid", flush=True)
    boot, test = Path("boot.sd"), Path("test.sd")
    with boot.open("wb") as f:
        f.truncate(128 << 20)
    data = bytearray(Path("../cp07-shared.img").read_bytes())
    if bad == "wallet":
        data[(START[0] + 161) * 512] ^= 1
    if bad == "occupied":
        data[OUTPUT] = 1
    with test.open("wb") as f:
        f.write(data)
        f.truncate(128 << 20)
    before = digest(boot)
    events = [("REMOVE BOOT SD", "eject -f bootcard")]
    for i in (1, 2, 3):
        events.append(("INSERT SHARED B", "change bootcard test.sd raw"))
        if bad and (i == 2 if bad == "substitution" else i == 1):
            events.append(("FAIL image bytes", None))
            break
        events.extend([("REMOVE SHARED B", "eject -f bootcard"), (f"round {i} OK", None)])
    if not bad:
        events.append(("PASS", None))
    log = Path("serial.log")
    cmd = ["qemu-system-arm", "-M", "raspi0", "-display", "none", "-serial", "file:serial.log",
           "-monitor", "stdio", "-kernel", "kernel.img", "-dtb", "emulated.dtb",
           "-initrd", "probe.gz", "-append", "console=ttyAMA0,115200 rdinit=/init panic=0",
           "-drive", "file=boot.sd,format=raw,if=sd,id=bootcard"]
    with open("monitor.log", "wb") as monitor:
        proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=monitor, stderr=monitor)
        try:
            seen = 0
            deadline = time.monotonic() + 100
            while seen < len(events):
                time.sleep(0.3)
                text = log.read_text(errors="replace") if log.exists() else ""
                if proc.poll() is not None or time.monotonic() > deadline or "Kernel panic" in text:
                    raise RuntimeError("guest failed or timed out")
                # Console and direct UART both report each event.
                rows = []
                for row in text.splitlines():
                    if row.startswith("CP07 ") and not row.startswith("CP07 Linux"):
                        if not rows or rows[-1] != row:
                            rows.append(row)
                for row in rows[seen:]:
                    print(row, flush=True)
                    expected, action = events[seen]
                    if row != "CP07 " + expected:
                        raise RuntimeError("expected " + expected)
                    if row == "CP07 round 1 OK" and bad == "substitution":
                        # With the card ejected, change a byte of the B2 FAT.
                        offset = (START[1] + 1) * 512
                        data[offset] ^= 1
                        with test.open("r+b") as f:
                            f.seek(offset)
                            f.write(data[offset:offset + 1])
                    if action:
                        proc.stdin.write((action + "\n").encode())
                        proc.stdin.flush()
                    seen += 1
                    deadline = time.monotonic() + 45
        except Exception:
            print(Path("monitor.log").read_text(errors="replace")[-600:])
            print("\n".join(s for s in text.splitlines() if "mmc" in s or "FAT" in s)[-1200:])
            raise
        finally:
            proc.terminate()
            proc.wait(timeout=10)
    if not bad:
        data[OUTPUT:OUTPUT + 512] = RECEIPT
    data.extend(bytes((128 << 20) - len(data)))
    if before != digest(boot) or hashlib.sha256(data).digest() != digest(test):
        raise RuntimeError("unexpected change on card")
    print("PASS both whole-card hashes match expected contents")


for case in (None, "wallet", "occupied", "substitution"):
    run(case)
