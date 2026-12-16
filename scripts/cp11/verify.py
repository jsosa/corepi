"""Verify a regular image against a separately trusted build and local policy."""
import argparse
import hashlib
from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
FIRMWARE = HERE.parents[1] / "tests/hardware/cp04/firmware.sha256"
SIZE = 128 * 1024 * 1024


def check_image(image, expected):
    if not image.is_file() or image.stat().st_size != SIZE:
        raise ValueError("expected a 128 MiB regular image")
    digest = hashlib.sha256()
    with image.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    if digest.hexdigest() != expected:
        raise ValueError("whole image digest mismatch")


def inspect(image, policy):
    # Independent of image.py and pack.py. Never mount, execute or unpack to root.
    boot, runtime = {}, {}
    for manifest in (FIRMWARE, HERE / "runtime.sha256"):
        for line in manifest.read_text().splitlines():
            digest, name = line.split()
            path = Path(name)
            if manifest == FIRMWARE or path.parent.name == "waveshare13":
                boot[path.name] = digest
            elif path.parent.name == "programs":
                runtime[path.name] = digest
            else:
                runtime["lib/" + path.name] = digest
    with tempfile.TemporaryDirectory() as folder:
        for name in [*boot, "probe.gz"]:
            dest = Path(folder) / name
            subprocess.run(["mcopy", "-i", f"{image}@@1048576", "::/" + name, dest], check=True)
            if name != "probe.gz" and hashlib.sha256(dest.read_bytes()).hexdigest() != boot[name]:
                raise ValueError("unexpected boot file " + name)
        archive = Path(folder) / "probe.gz"

        def member(name):
            return subprocess.check_output(["bsdtar", "-xOf", archive, name])

        inventory = subprocess.check_output(["bsdtar", "-tf", archive]).decode().splitlines()
        expected = {"proc", "dev", "lib", "run", "tmp", "media", "sys", "dev/console",
                    "policy.json", *runtime}
        if sorted(inventory) != sorted(expected):
            raise ValueError("unexpected archive inventory")
        for name, digest in runtime.items():
            if hashlib.sha256(member(name)).hexdigest() != digest:
                raise ValueError("unexpected runtime file " + name)
        if member("policy.json") != policy.read_bytes():
            raise ValueError("policy mismatch")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("trusted_sha256")
    parser.add_argument("policy", type=Path)
    args = parser.parse_args()
    check_image(args.image, args.trusted_sha256)
    inspect(args.image, args.policy)
    print("PASS CP11 image, boot files, ARM executables, modules, libraries and local policy")
