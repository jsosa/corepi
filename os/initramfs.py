"""Create a deterministic newc archive without root, including /dev/console."""
import argparse
import gzip
import hashlib
import json
from pathlib import Path
import stat

archive = bytearray()


def entry(name, mode, data=b"", major=0, minor=0):
    name = name.encode() + b"\0"
    fields = (len(archive) + 1, mode, 0, 0, 1, 0, len(data), 0, 0,
              major, minor, len(name), 0)
    archive.extend(b"070701" + b"".join(b"%08x" % n for n in fields) + name)
    archive.extend(bytes(-len(archive) % 4))
    archive.extend(data)
    archive.extend(bytes(-len(archive) % 4))


def pack():
    parser = argparse.ArgumentParser()
    task = parser.add_mutually_exclusive_group()
    task.add_argument("--cp06", action="store_true")
    task.add_argument("--cp10", action="store_true")
    task.add_argument("--cp09", action="store_true")
    task.add_argument("--cp08", action="store_true")
    task.add_argument("--cp07", action="store_true")
    parser.add_argument("--fixture-dir", type=Path, help="Read the CP-10 test pair in place")
    args = parser.parse_args()
    if args.fixture_dir is not None and not args.cp10:
        parser.error("--fixture-dir requires --cp10")
    fixture = args.fixture_dir or Path(".")
    sdk = Path("sdk/arm-buildroot-linux-gnueabihf/sysroot")
    for folder in ("proc", "dev", "lib", "run", "tmp"):
        entry(folder, stat.S_IFDIR | 0o755)
    if args.cp07:
        entry("media", stat.S_IFDIR | 0o700)
        entry("expected", stat.S_IFREG | 0o400, Path("Card-B/wallet.dat").read_bytes() +
              Path("Card-B/input.psbt").read_bytes())
    if args.cp08 or args.cp09 or args.cp10:
        entry("media", stat.S_IFDIR | 0o700)
    if args.cp06 or args.cp07 or args.cp08 or args.cp09 or args.cp10:
        entry("sys", stat.S_IFDIR | 0o755)
        for name in ("nls_iso8859-1.ko", "nls_utf8.ko"):
            entry("lib/" + name, stat.S_IFREG | 0o444, (Path("modules") / name).read_bytes())
    entry("dev/console", stat.S_IFCHR | 0o600, major=5, minor=1)
    for name in ("init", "bitcoind", "bitcoin-cli"):
        entry(name, stat.S_IFREG | 0o755, (Path("programs") / name).read_bytes())
    for name in ("ld-linux-armhf.so.3", "libatomic.so.1", "libc.so.6",
                 "libgcc_s.so.1", "libm.so.6", "libstdc++.so.6"):
        folder = "usr/lib" if name == "libstdc++.so.6" else "lib"
        entry("lib/" + name, stat.S_IFREG | 0o755, (sdk / folder / name).read_bytes())
    if args.cp08 or args.cp09 or args.cp10:
        # The generated regtest policy differs between hosts. Authenticate
        # the common executable and library prefix independently.
        print("CP10" if args.cp10 else "CP09" if args.cp09 else "CP08", "common SHA256", hashlib.sha256(archive).hexdigest())
        data = (fixture / "policy.json").read_bytes()
        policy = json.loads(data)
        keys = {"wallet", "psbt", "inputs", "funding"}
        keys.update({"outputs", "change"} if args.cp10 else {"recipient"})
        if (set(policy) != keys
                or policy["wallet"] != hashlib.sha256((fixture / "Card-B/wallet.dat").read_bytes()).hexdigest()
                or policy["psbt"].encode("ascii") != (fixture / "Card-B/input.psbt").read_bytes()):
            raise ValueError("CP08 fixture mismatch")
        entry("policy.json", stat.S_IFREG | 0o400, data)
    entry("TRAILER!!!", 0)
    Path("boot").mkdir(exist_ok=True)
    with gzip.GzipFile("boot/probe.gz", "wb", mtime=0) as f:
        f.write(archive)
    print("Uncompressed newc SHA256", hashlib.sha256(archive).hexdigest())


if __name__ == "__main__":
    pack()
