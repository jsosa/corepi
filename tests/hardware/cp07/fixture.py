"""Build a public dummy file and a disposable FAT16 test image, never a device."""
from pathlib import Path
import hashlib
import struct


def build():
    # One 8 MiB partition at 1 MiB, 512-byte clusters, 2 FATs and 512 root entries.
    first, sectors, fat = 2048, 16384, 64
    image = bytearray((first + sectors) * 512)
    struct.pack_into("<B3sB3sII", image, 446, 0, bytes(3), 6, b"\xfe\xff\xff", first, sectors)
    image[510:512] = b"\x55\xaa"
    volume = memoryview(image)[first * 512:]
    struct.pack_into("<3s8sHBHBHHBHHHII", volume, 0, b"\xeb\x3c\x90", b"COREPI07",
                     512, 1, 1, 2, 512, sectors, 0xf8, fat, 32, 64, first, 0)
    label = b"CP07TEST   "
    struct.pack_into("<BBBI11s8s", volume, 36, 128, 0, 41, 7007, label, b"FAT16   ")
    volume[510:512] = b"\x55\xaa"
    dummy = b"COREPI CP07 PUBLIC DUMMY ONLY\n".ljust(512, b".") + bytes(range(256)) * 254
    clusters = len(dummy) // 512
    for start in (1, 1 + fat):
        chain = [0xfff8, 0xffff, *range(3, clusters + 2), 0xffff]
        struct.pack_into(f"<{len(chain)}H", volume, start * 512, *chain)
    root = (1 + 2 * fat) * 512
    struct.pack_into("<11sB", volume, root, label, 8)
    struct.pack_into("<11sB14xHI", volume, root + 32, b"DUMMY   BIN", 1, 2, len(dummy))
    data = root + 512 * 32
    volume[data:data + len(dummy)] = dummy
    return dummy, image


if __name__ == "__main__":
    for name, content in zip(("dummy.bin", "cp07-wallet-test.img"), build()):
        with Path(name).open("xb") as out:
            out.write(content)
        print(hashlib.sha256(content).hexdigest(), name)
