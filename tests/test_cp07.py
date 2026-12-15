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
                         "f3b94213bf37b9e517bdf632ff742056a55cda01c723caabe9331be74114823a")
        self.assertEqual(self.image[510:512], b"\x55\xaa")
        self.assertEqual(self.image[450], 0xda)
        first, size = struct.unpack_from("<II", self.image, 454)
        self.assertEqual((first, size), (2048, 16384))
        self.assertEqual(self.image[466], 0xda)
        self.assertEqual(struct.unpack_from("<II", self.image, 470), (first + size, size))
        self.assertEqual(len(self.image), (first + 2 * size) * 512)

    def test_transaction_slot(self):
        volume = memoryview(self.image)[9 << 20:]
        self.assertEqual(volume[512:65*512], volume[65*512:129*512])
        self.assertEqual(struct.unpack_from("<HH", volume, 516), (65535, 65535))
        for index, name, attr in [(1, b"REQUEST BIN", 1), (2, b"RESULT  BIN", 32)]:
            self.assertEqual(struct.unpack_from("<11sB14xHI", volume, 129*512 + index*32),
                             (name, attr, index+1, 512))
        self.assertEqual(volume[162*512:163*512], bytes(512))
        self.assertTrue(bytes(volume[161*512:162*512]).startswith(b"COREPI CP07 TEST REQUEST"))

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
