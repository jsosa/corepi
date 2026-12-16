"""Check offline staging guards without creating a real tag or signing key."""
import gzip
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

if sys.version_info >= (3, 11):
    from build import candidate


@unittest.skipIf(sys.version_info < (3, 11), "release tools require Python 3.11+")
class ReleaseTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.a = self.root / "a"
        self.b = self.root / "b"
        self.a.write_bytes(b"same")
        self.b.write_bytes(b"same")

    def test_alpha_only(self):
        with patch.object(candidate, "ROOT", self.root):
            for invalid in ["v0.1.0-alpha.1", "0.1.0", "0.1.0-alpha.0", "../other", "0.1.0-alpha.01"]:
                (self.root / "VERSION").write_text(invalid)
                with self.assertRaises(ValueError):
                    candidate.version()

    def test_wrong_tag(self):
        with patch.object(candidate, "git", side_effect=["commit", "", "other"]):
            with self.assertRaisesRegex(ValueError, "VERSION tag"):
                candidate.revision(True)

    def test_dirty_checkout(self):
        with patch.object(candidate, "git", side_effect=["commit", " M src/main.c"]):
            with self.assertRaisesRegex(ValueError, "tracked changes"):
                candidate.revision(False)

    def test_identical_path(self):
        with self.assertRaisesRegex(ValueError, "separate"):
            candidate.compare(self.a, self.a)

    @patch("build.verify.SIZE", 4)
    def test_compare(self):
        self.assertEqual(candidate.compare(self.a, self.b), candidate.sha(self.a))
        self.b.write_bytes(b"diff")
        with self.assertRaisesRegex(ValueError, "digest mismatch"):
            candidate.compare(self.a, self.b)

    def test_deterministic_gzip(self):
        for src in [self.a, self.b]:
            candidate.compress(src, src.with_suffix(".gz"))
        self.assertEqual(candidate.sha(self.root / "a.gz"), candidate.sha(self.root / "b.gz"))
        self.assertEqual(gzip.decompress((self.root / "a.gz").read_bytes()), b"same")
