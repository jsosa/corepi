"""Generate a throwaway wallet with a public four-digit regtest passphrase."""
import argparse
import os
from pathlib import Path
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "cp08"))
from fixture import prepare

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--bitcoind", type=Path, required=True)
    args = parser.parse_args()
    os.umask(0o077)
    with tempfile.TemporaryDirectory(prefix="cp09-") as tmp:
        prepare(args.bitcoind.resolve(strict=True), Path(tmp), "1234")
