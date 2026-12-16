"""Create a separate disposable host-only pair, verify it, then discard it."""
from pathlib import Path
from tempfile import TemporaryDirectory
import os
import sys
from fixture import LABEL, Failure, Node, prepare, require, verify


def main():
    binary = Path(sys.argv[1]).resolve(strict=True)
    os.umask(0o077)
    cwd = Path.cwd()
    with TemporaryDirectory() as folder:
        try:
            os.chdir(folder)
            root = Path.cwd()
            prepare(binary, root)
            with Node(binary, root / "signer") as core:
                core.rpc("restorewallet", ["signer", str(root / "Card-B/wallet.dat"), False])
                request = Path("Card-B/input.psbt").read_text()
                core.rpc("walletpassphrase", [LABEL, 10], "signer")
                try:
                    signed = core.rpc("walletprocesspsbt", [request, True, "ALL", True, True], "signer")
                finally:
                    core.rpc("walletlock", wallet="signer")
                require(signed["complete"], "incomplete")
                core.rpc("unloadwallet", ["signer", False])
            verify_path = Path("signed.psbt")
            verify_path.write_text(signed["psbt"])
            verify(binary, root, verify_path)
            (root / "negative").mkdir()
            try:
                verify(binary, root / "negative", Path("Card-B/input.psbt"))
            except Failure as exc:
                require(str(exc) == "incomplete", "unexpected failure")
                print("PASS CP08 unsigned rejected")
            else:
                raise Failure("unsigned accepted")
        finally:
            os.chdir(cwd)


if __name__ == "__main__":
    main()
