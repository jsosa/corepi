"""Guest controls the removal gate. Eject a scratch SD only after the prompt."""
from pathlib import Path
import subprocess
import time
import hashlib
import struct

card = Path("test.sd")
with card.open("xb") as f:
    f.truncate(128 * 1024 * 1024)
    f.seek(446)
    f.write(struct.pack("<B3sB3sII", 0x80, bytes([0,1,1]), 12, bytes([63,32,127]), 2048, 260096))
    f.seek(510)
    f.write(b"\x55\xaa")
original = hashlib.sha256(card.read_bytes()).digest()


def run(with_card):
    log = Path("card.log" if with_card else "empty.log")
    cmd = ["qemu-system-arm", "-M", "raspi0", "-display", "none", "-serial", "file:"+str(log),
           "-monitor", "stdio", "-kernel", "kernel.img", "-dtb", "emulated.dtb",
           "-initrd", "probe.gz", "-append", "console=ttyAMA0,115200 rdinit=/init panic=0" +
           (" corepi.lcd=waveshare13" if with_card else "")]
    if with_card:
        cmd += ["-drive", "file=test.sd,format=raw,if=sd,id=bootcard"]
    with open("monitor.log", "wb") as monitor:
        proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=monitor, stderr=monitor)
        ejected = False
        try:
            for _ in range(1200 if with_card else 120):
                time.sleep(0.5)
                text = log.read_text(errors="replace") if log.exists() else ""
                if proc.poll() is not None or "Kernel panic" in text or "Internal error:" in text:
                    break
                if "CP06 REMOVE BOOT SD" in text and not ejected:
                    if not with_card or "CP06 PASS" in text or "absent RPC" in text:
                        raise RuntimeError("premature removal or success")
                    proc.stdin.write(b"eject -f bootcard\n")
                    proc.stdin.flush()
                    ejected = True
                if "CP06 FAIL" in text or "CP06 PASS" in text:
                    break
        finally:
            proc.terminate()
            proc.wait(timeout=10)
    for row in dict.fromkeys(text.splitlines()):
        if row.startswith(("CP06", "Pi LCD")):
            print(row)
    if not with_card:
        if "CP06 FAIL no boot SD" in text and "CP06 REMOVE" not in text and "CP06 PASS" not in text:
            return
    elif (ejected and "CP06 PASS" in text and "CP06 FAIL" not in text and
          all(f"CP06 absent RPC {i} OK" in text for i in range(1,4))):
        return
    print(Path("monitor.log").read_text(errors="replace")[-1000:])
    print("\n".join(s for s in text.splitlines() if "mmc" in s or "sdhost" in s)[-1500:])
    raise RuntimeError("unexpected probe result")


run(False)
run(True)
if hashlib.sha256(card.read_bytes()).digest() != original:
    raise RuntimeError("scratch card changed")
print("PASS no-card rejection, controlled SD ejection, unchanged disk and three fresh RPCs")
