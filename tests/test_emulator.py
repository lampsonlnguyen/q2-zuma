import sys
import tempfile
import unittest
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
from run_zuma import command

class LauncherTests(unittest.TestCase):
    def test_missing_bundle(self):
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaises(ValueError):
                command(Path(d)/"44444", Path(d)/"eapp")
    def test_command(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            bundle = root/"44444"
            (bundle/"Executables").mkdir(parents=True)
            binary = root/"eapp"
            binary.touch()
            self.assertEqual(command(bundle,binary,True),
                             [str(binary.resolve()),str(bundle.resolve()),"--headless"])

if __name__ == "__main__":
    unittest.main()
