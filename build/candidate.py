"""Compare two physical builds, then stage a local unsigned regtest candidate."""
import argparse
import gzip
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

if __package__:
    from .setting import settings
    from .verify import ROOT, check_image, inspect
else:
    from setting import settings
    from verify import ROOT, check_image, inspect


def git(*args):
    return subprocess.check_output(["git", "-C", ROOT, *args]).decode().strip()


def version():
    value = (ROOT / "VERSION").read_text().strip()
    if not re.fullmatch(r"(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)-alpha\.[1-9]\d*", value):
        raise ValueError("expected an alpha VERSION")
    return value


def revision(tagged):
    tag = "v" + version()
    commit = git("rev-parse", "HEAD")
    if git("status", "--porcelain", "--untracked-files=no"):
        raise ValueError("commit tracked changes before staging")
    if tagged and git("rev-parse", "--verify", f"refs/tags/{tag}^{{commit}}") != commit:
        raise ValueError("VERSION tag must point at HEAD")
    return commit


def sha(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def compare(a, b):
    if a.samefile(b):
        raise ValueError("two separate images required")
    digest = sha(a)
    check_image(a, digest)
    check_image(b, digest)
    return digest


def compress(source, dest):
    with source.open("rb") as data, dest.open("xb") as output:
        with gzip.GzipFile(filename="", mode="wb", fileobj=output, mtime=0) as gz:
            shutil.copyfileobj(data, gz)
    with gzip.open(dest, "rb") as gz:
        if hashlib.file_digest(gz, "sha256").hexdigest() != sha(source):
            raise ValueError("gzip round trip failed")


def stage(a, b, fixture, output, tagged):
    commit = revision(tagged)
    config = settings()
    hardware = config["hardware"]
    if (hardware["network"], hardware["target"], hardware["display"],
            hardware["architecture"]) != ("regtest", "pizero", "waveshare13", "armv6-eabihf"):
        raise ValueError("unsupported target")
    digest = compare(a, b)
    inspect(b, fixture / "policy.json", alpha=True)
    name = f"corepi-v{version()}-{hardware['target']}-regtest"
    if output.exists():
        raise FileExistsError(output)
    output.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=output.parent) as folder:
        temp = Path(folder)
        dest = temp / "staging"
        dest.mkdir()
        image = dest / (name + ".img.gz")
        compress(a, image)
        if sha(a) != digest:
            raise ValueError("image changed during packaging")
        source = temp / "source.tar"
        git("archive", "--format=tar", "--prefix=corepi/", "--output=" + str(source), commit)
        compress(source, dest / "source.tar.gz")
        pins = ["config/runtime.sha256", "config/boot.sha256", "os/firmware.sha256",
                "os/modules.sha256"]
        manifest = dict(version=version(), commit=commit, tagged=tagged, fixture_bound=True,
                        image_sha256=digest, dependencies=config,
                        pin_files={pin: sha(ROOT / pin) for pin in pins},
                        artifacts={f.name: sha(f) for f in dest.iterdir()})
        (dest / "build-manifest.json").write_text(json.dumps(manifest, indent=2, sort_keys=True) + "\n")
        sums = "".join(f"{sha(p)}  {p.name}\n" for p in sorted(dest.iterdir()))
        (dest / "SHA256SUMS").write_text(sums)
        if revision(tagged) != commit:
            raise ValueError("source changed while packaging")
        dest.rename(output)
    print("Unsigned fixture-bound regtest files staged locally in", output)


if __name__ == "__main__":
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("a", type=Path)
    parser.add_argument("b", type=Path)
    parser.add_argument("fixture", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--tagged", action="store_true")
    args = parser.parse_args()
    stage(args.a, args.b, args.fixture, args.output, args.tagged)
