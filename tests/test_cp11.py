import hashlib
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

from scripts.cp11 import verify


class ImageTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.image = Path(tmp.name) / "regular.img"
        self.image.write_bytes(b"abcd")
        self.digest = hashlib.sha256(b"abcd").hexdigest()

    @patch.object(verify, "SIZE", 4)
    def test_digest(self):
        verify.check_image(self.image, self.digest)
        self.image.write_bytes(b"abce")
        with self.assertRaisesRegex(ValueError, "digest mismatch"):
            verify.check_image(self.image, self.digest)

    def test_truncated_even_with_matching_digest(self):
        with self.assertRaisesRegex(ValueError, "128 MiB"):
            verify.check_image(self.image, self.digest)


class ArchiveTests(unittest.TestCase):
    """Exercise the reader with synthetic files and no external tools."""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.policy = self.root / "local.json"
        self.policy.write_bytes(b"{}")
        self.files = {"init": b"program", "lib/a.ko": b"module", "policy.json": b"{}"}
        self.inventory = ["proc", "dev", "lib", "run", "tmp", "media", "sys", "dev/console",
                          *self.files]
        self.firmware = self.root / "firmware.sha256"
        self.firmware.write_text(hashlib.sha256(b"kernel").hexdigest() + "  kernel.img\n")
        (self.root / "runtime.sha256").write_text(
            hashlib.sha256(b"program").hexdigest() + "  programs/init\n" +
            hashlib.sha256(b"module").hexdigest() + "  modules/a.ko\n")

    def read(self):
        def copy(command, check):
            self.assertTrue(check)
            command[-1].write_bytes(b"kernel")

        def archive(command):
            if command[1] == "-tf":
                return "\n".join(self.inventory).encode()
            return self.files[command[-1]]

        with patch.object(verify, "HERE", self.root), patch.object(verify, "FIRMWARE", self.firmware), \
                patch.object(verify.subprocess, "run", copy), \
                patch.object(verify.subprocess, "check_output", archive):
            verify.inspect(self.root / "synthetic.img", self.policy)

    def test_inventory(self):
        self.read()
        for extra in ("init", "unexpected"):
            self.inventory.append(extra)
            with self.assertRaisesRegex(ValueError, "inventory"):
                self.read()
            self.inventory.pop()

    def test_member_hashes(self):
        for name in ("init", "lib/a.ko"):
            original = self.files[name]
            self.files[name] = b"other"
            with self.assertRaisesRegex(ValueError, "runtime"):
                self.read()
            self.files[name] = original

    def test_local_policy(self):
        self.policy.write_bytes(b"other")
        with self.assertRaisesRegex(ValueError, "policy mismatch"):
            self.read()
