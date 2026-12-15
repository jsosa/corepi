"""Create only public CP-07 transport fixtures in a new local folder."""
from pathlib import Path
import hashlib

WALLET = b"COREPI CP07 DUMMY ONLY - NOT A WALLET\n".ljust(512, b".") + bytes(range(256)) * 254
REQUEST = b"COREPI CP07 DUMMY ONLY - NOT A PSBT\n".ljust(512, b".")
RECEIPT = b"COREPI CP07 TEST RECEIPT ONLY\n"


def create(directory):
    directory.mkdir()
    for name, content in (("wallet.dat", WALLET), ("input.psbt", REQUEST)):
        path = directory / name
        with path.open("xb") as out:
            out.write(content)
        print(hashlib.sha256(content).hexdigest(), path)


if __name__ == "__main__":
    create(Path("Card-B"))
