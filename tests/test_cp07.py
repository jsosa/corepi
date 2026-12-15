"""Check the disposable card format without mounting any filesystem."""
import hashlib
from pathlib import Path
import runpy
import struct
import unittest


class RehearsalCard(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        generator = Path(__file__).parent / "hardware/cp07/fixture.py"
        cls.dummy, cls.image = runpy.run_path(str(generator))["build"]()

    def test_public_image(self):
        self.assertEqual(hashlib.sha256(self.image).hexdigest(),
                         "5724c71ba8ee567a2cea993f2ee2ecbf932c38a36a104d53fdab44fec5e1c44e")
        self.assertEqual(self.image[510:512], b"\x55\xaa")
        self.assertEqual(self.image[450], 6)
        first, size = struct.unpack_from("<II", self.image, 454)
        self.assertEqual((first, size), (2048, 16384))
        self.assertEqual(len(self.image), (first + size) * 512)

    def test_read_only_file_chain(self):
        volume = memoryview(self.image)[1048576:]
        self.assertEqual(volume[510:512], b"\x55\xaa")
        self.assertEqual(volume[512:65*512], volume[65*512:129*512])
        root = 129 * 512
        name, attr, cluster, length = struct.unpack_from("<11sB14xHI", volume, root + 32)
        self.assertEqual((name, attr, length), (b"DUMMY   BIN", 1, 65536))
        payload = bytearray()
        for _ in range(length // 512):
            self.assertTrue(2 <= cluster < 130)
            offset = (161 + cluster - 2) * 512
            payload.extend(volume[offset:offset + 512])
            cluster, = struct.unpack_from("<H", volume, 512 + 2 * cluster)
        self.assertEqual(cluster, 0xffff)
        self.assertEqual(payload, self.dummy)
