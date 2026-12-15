"""Disposable CP-07 image. Only create new regular files in the build directory."""
from pathlib import Path
import hashlib
import struct

SECTOR = 512
SIZE = 16384
START = (2048, 2048 + SIZE)
DATA = 161
OUTPUT = (START[1] + DATA + 1) * SECTOR
RECEIPT = b"COREPI CP07 TEST RECEIPT ONLY\n".ljust(SECTOR, b"\0")
REQUEST = b"COREPI CP07 TEST REQUEST ONLY\n".ljust(SECTOR, b"\0")


def volume(image, index, label, files):
    first = START[index]
    # Non-automount data type. The probe explicitly mounts FAT16 read-only.
    struct.pack_into("<B3sB3sII", image, 446 + 16 * index, 0, bytes(3), 0xda,
                     b"\xfe\xff\xff", first, SIZE)
    v = memoryview(image)[first * SECTOR:(first + SIZE) * SECTOR]
    struct.pack_into("<3s8sHBHBHHBHHHII", v, 0, b"\xeb\x3c\x90", b"COREPI07",
                     SECTOR, 1, 1, 2, 512, SIZE, 0xf8, 64, 32, 64, first, 0)
    struct.pack_into("<BBBI11s8s", v, 36, 128, 0, 41, 7007 + index, label, b"FAT16   ")
    v[510:512] = b"\x55\xaa"
    root = 129 * SECTOR
    struct.pack_into("<11sB", v, root, label, 8)
    chain = [0xfff8, 0xffff]
    for i, (name, attr, content) in enumerate(files, 1):
        cluster = len(chain)
        assert len(content) and len(content) % SECTOR == 0
        chain.extend(range(cluster + 1, cluster + len(content) // SECTOR))
        chain.append(0xffff)
        struct.pack_into("<11sB14xHI", v, root + 32 * i, name, attr, cluster, len(content))
        offset = (DATA + cluster - 2) * SECTOR
        v[offset:offset + len(content)] = content
    for start in (1, 65):
        struct.pack_into(f"<{len(chain)}H", v, start * SECTOR, *chain)


def build():
    image = bytearray((START[1] + SIZE) * SECTOR)
    image[510:512] = b"\x55\xaa"
    dummy = b"COREPI CP07 PUBLIC DUMMY ONLY\n".ljust(SECTOR, b".") + bytes(range(256)) * 254
    volume(image, 0, b"CP07WALLET ", [(b"DUMMY   BIN", 1, dummy)])
    volume(image, 1, b"CP07TX     ", [(b"REQUEST BIN", 1, REQUEST),
                                       (b"RESULT  BIN", 32, bytes(SECTOR))])
    return dummy, image


if __name__ == "__main__":
    _, image = build()
    with Path("cp07-shared.img").open("xb") as out:
        out.write(image)
    print(hashlib.sha256(image).hexdigest(), "cp07-shared.img")
