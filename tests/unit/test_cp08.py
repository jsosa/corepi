"""Host checks for the isolated CP-08 verifier and packaging boundary."""
import importlib.util
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

spec = importlib.util.spec_from_file_location("cp08", Path(__file__).parents[1] / "hardware/cp08/fixture.py")
fixture = importlib.util.module_from_spec(spec)
spec.loader.exec_module(fixture)


class VerifierTests(unittest.TestCase):
    def test_reject_empty_and_oversized(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "signed.psbt"
            for data in (b"", b"x" * 16385):
                path.write_bytes(data)
                with self.assertRaises(fixture.Failure):
                    fixture.read_signed(path)

    def test_reject_link(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "signed.psbt"
            path.symlink_to(__file__)
            with self.assertRaises(OSError):
                fixture.read_signed(path)

    def test_treat_as_opaque(self):
        with TemporaryDirectory() as tmp:
            path = Path(tmp) / "signed.psbt"
            path.write_bytes(b"CP08")
            self.assertEqual(fixture.read_signed(path), "CP08")
