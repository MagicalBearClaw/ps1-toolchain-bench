import tempfile
import unittest
from pathlib import Path

from ps1bench.build import EXE_HEADER_SIZE, check_bin


class CheckBinTest(unittest.TestCase):
    def check(self, exe, binary):
        with tempfile.TemporaryDirectory() as d:
            (Path(d) / "t.ps-exe").write_bytes(exe)
            (Path(d) / "t.bin").write_bytes(binary)
            return check_bin(Path(d) / "t.bin", Path(d) / "t.ps-exe")

    def test_is_the_exe_without_its_header(self):
        self.assertIsNone(self.check(bytes(EXE_HEADER_SIZE) + b"code", b"code"))

    def test_differs(self):
        self.assertIsNotNone(self.check(bytes(EXE_HEADER_SIZE) + b"code", b"cod"))
        self.assertIsNotNone(self.check(bytes(EXE_HEADER_SIZE), b""))


if __name__ == "__main__":
    unittest.main()
