"""Public transport placeholders. Never read a user's wallet or PSBT."""
from pathlib import Path
import runpy
import tempfile
import unittest
from contextlib import redirect_stdout
import io


class Files(unittest.TestCase):
    def setUp(self):
        generator = Path(__file__).parents[1] / "hardware/cp07/fixture.py"
        self.fixture = runpy.run_path(str(generator))
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.folder = Path(temp.name) / "Card-B"
        with redirect_stdout(io.StringIO()):
            self.fixture["create"](self.folder)

    def test_only_inputs(self):
        self.assertEqual(sorted(p.name for p in self.folder.iterdir()), ["input.psbt", "wallet.dat"])
        self.assertEqual((self.folder / "wallet.dat").stat().st_size, 65536)
        self.assertEqual((self.folder / "input.psbt").stat().st_size, 512)

    def test_placeholders(self):
        for name, kind in (("wallet.dat", b"WALLET"), ("input.psbt", b"PSBT")):
            data = (self.folder / name).read_bytes()
            self.assertTrue(data.startswith(b"COREPI CP07 DUMMY ONLY - NOT A " + kind))

    def test_existing_folder_rejected(self):
        wallet = self.folder / "wallet.dat"
        wallet.write_bytes(b"keep")
        with self.assertRaises(FileExistsError):
            self.fixture["create"](self.folder)
        self.assertEqual(wallet.read_bytes(), b"keep")
