"""Create a 128 MiB MBR image from a tested probe. Never open a block device."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
DIGESTS = ROOT / "os/firmware.sha256"
OFFSET = 2048
SECTORS = 128 * 2048 - OFFSET


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--waveshare13", action="store_true", help="Enable SKU 14972 on GPIO")
    parser.add_argument("--alpha", action="store_true")
    task = parser.add_mutually_exclusive_group()
    task.add_argument("--cp10", dest="task", action="store_const", const="cp10", help="Regtest policy")
    task.add_argument("--cp09", dest="task", action="store_const", const="cp09", help="Regtest controls")
    task.add_argument("--cp08", dest="task", action="store_const", const="cp08", help="Disposable end-to-end signing")
    task.add_argument("--cp07", dest="task", action="store_const", const="cp07", help="Rehearse SD swaps")
    task.add_argument("--cp06", dest="task", action="store_const", const="cp06", help="Test RAM boot")
    task.add_argument("--cp05", dest="task", action="store_const", const="cp05", help="Package the disposable signing benchmark")
    parser.set_defaults(task="cp04")
    args = parser.parse_args()
    image_path = Path(f"corepi-{args.task}.img")
    if args.alpha and (args.task != "cp10" or not args.waveshare13):
        parser.error("alpha requires --cp10 --waveshare13")
    template = ROOT / ("os/boot" if args.alpha else "scripts/cp04")
    payload = "corepi.gz" if args.alpha else "probe.gz"
    config = template
    if args.waveshare13:
        config = Path("waveshare13")
        config.mkdir()
        (config / "cmdline.txt").write_text((template / "cmdline.txt").read_text().strip()
                                            + " corepi.lcd=waveshare13\n")
        (config / "config.txt").write_text((template / "config.txt").read_text()
                                           + "dtparam=spi=off\ngpio=24=op,dh\n")
        shutil.copyfile("boot/probe.gz", config / payload)
    files = [config / "config.txt", config / "cmdline.txt", config / payload if args.waveshare13 else Path("boot/probe.gz")]
    for line in DIGESTS.read_text().splitlines():
        expected, name = line.split()
        path = Path("boot") / name
        if digest(path) != expected:
            raise ValueError(f"unexpected firmware hash for {name}")
        files.append(path)

    with tempfile.TemporaryDirectory() as folder:
        fat = Path(folder) / "boot.fat"
        with fat.open("xb") as partition:
            partition.truncate(SECTORS * 512)
        # Keep the CP-10 file payload unchanged. Fix FAT timestamps and both
        # copies of the volume serial, which mformat otherwise randomizes.
        env = os.environ.copy()
        serial = []
        if args.task == "cp10":
            env.update(LC_ALL="C.UTF-8", TZ="UTC", SOURCE_DATE_EPOCH="1704067200")
            serial = ["-N", "0x43503131"]
        subprocess.run(["mformat", *serial, "-i", fat, "-F", "-h", "64", "-s", "32",
                        "-H", str(OFFSET), "-T", str(SECTORS), "-v", "COREPI", "::"], check=True, env=env)
        subprocess.run(["mcopy", "-i", fat, *files, "::/"], check=True, env=env)
        if shutil.which("fsck.fat"):
            subprocess.run(["fsck.fat", "-n", fat], check=True)
        elif shutil.which("fsck_msdos"):
            subprocess.run(["fsck_msdos", "-n", fat], check=True)

        # FAT32 LBA, first cylinder 1, final cylinder 127 at 64 heads x 32 sectors.
        mbr = bytearray(512)
        struct.pack_into("<B3sB3sII", mbr, 446, 0x80, bytes([0, 1, 1]), 0x0c,
                         bytes([63, 32, 127]), OFFSET, SECTORS)
        mbr[510:] = b"\x55\xaa"
        with image_path.open("xb") as dest, fat.open("rb") as source:
            dest.write(mbr)
            dest.seek(OFFSET * 512)
            shutil.copyfileobj(source, dest)
        if image_path.stat().st_size != 128 * 1024 * 1024:
            raise ValueError("unexpected image size")
        with image_path.open("rb") as image:
            sector = image.read(512)
            if sector[510:] != b"\x55\xaa" or sector[450] != 0x0c:
                raise ValueError("invalid MBR")
            start, length = struct.unpack_from("<II", sector, 454)
            image.seek(start * 512)
            bpb = image.read(512)
            if (bpb[82:90] != b"FAT32   " or bpb[510:] != b"\x55\xaa"
                    or struct.unpack_from("<II", bpb, 28) != (start, length)
                    or (start + length) * 512 != image_path.stat().st_size):
                raise ValueError("partition and FAT32 metadata disagree")
        for path in files:
            copy = Path(folder) / path.name
            subprocess.run(["mcopy", "-i", f"{image_path}@@{OFFSET * 512}",
                            "::/" + path.name, copy], check=True)
            if digest(copy) != digest(path):
                raise ValueError(f"image readback failed for {path.name}")
            print("OK", path.name)
    print(digest(image_path), image_path)


if __name__ == "__main__":
    main()
