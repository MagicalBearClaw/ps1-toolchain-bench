import shutil
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest import mock

from ps1bench import psyq
from ps1bench.psyq import PsyqError, convert, member_names, split_lib


def entry(name: str, exports: list[str], obj: bytes) -> bytes:
    """One module of a Psy-Q .LIB: name, date, header and entry sizes, exports, object."""
    names = b"".join(bytes([len(e)]) + e.encode() for e in exports) + b"\0"
    header = 20 + len(names)
    return (name.ljust(8).encode() + struct.pack("<III", 0x12345678, header, header + len(obj))
            + names + obj)


class SplitLibTest(unittest.TestCase):
    def test_splits_modules_in_order(self):
        data = (b"LIB\x01" + entry("PAD", ["PadInit", "PadRead"], b"LNK\x02pad")
                + entry("VSYNC", ["VSync"], b"LNK\x02vsync"))
        modules = split_lib(data)
        self.assertEqual([m.name for m in modules], ["PAD", "VSYNC"])
        self.assertEqual(modules[0].exports, ("PadInit", "PadRead"))
        self.assertEqual(modules[1].obj, b"LNK\x02vsync")

    def test_module_without_exports(self):
        modules = split_lib(b"LIB\x01" + entry("DATA", [], b"LNK\x02d"))
        self.assertEqual(modules[0].exports, ())
        self.assertEqual(modules[0].obj, b"LNK\x02d")

    def test_rejects_other_files(self):
        with self.assertRaisesRegex(PsyqError, "not a Psy-Q library"):
            split_lib(b"!<arch>\n")

    def test_rejects_a_truncated_library(self):
        data = b"LIB\x01" + entry("PAD", ["PadInit"], b"LNK\x02pad")
        with self.assertRaisesRegex(PsyqError, "PAD"):
            split_lib(data[:-1])

    def test_rejects_a_module_that_is_not_an_object(self):
        with self.assertRaisesRegex(PsyqError, "PAD"):
            split_lib(b"LIB\x01" + entry("PAD", ["PadInit"], b"junk"))


class MemberNamesTest(unittest.TestCase):
    def test_lowercase_and_unique(self):
        # Names are cut to 8 characters, so a library can repeat one:
        # LIBGTE has three PRS_F4S_ modules. Each needs its own file.
        self.assertEqual(member_names(["PRS_F4S_", "PAD", "PRS_F4S_", "PRS_F4S_"]),
                         ["prs_f4s_.o", "pad.o", "prs_f4s_-2.o", "prs_f4s_-3.o"])


def fake_parser(parser, obj, out):
    """Convert every object but one named BAD."""
    if obj.stem == "bad":
        return "Unknown expression type 54"
    out.write_bytes(b"ELF " + obj.read_bytes())
    return None


def fake_ar(cmd, cwd, **kwargs):
    Path(cmd[2]).write_text(" ".join(cmd[3:]), encoding="utf-8")
    return subprocess.CompletedProcess(cmd, 0, "", "")


class ConvertTest(unittest.TestCase):
    def setUp(self):
        self.dir = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.dir)
        self.sdk = self.dir / "sdk"
        (self.sdk / "lib").mkdir(parents=True)
        (self.sdk / "include" / "SYS").mkdir(parents=True)
        (self.sdk / "include" / "LIBETC.H").write_text("etc", encoding="utf-8")
        (self.sdk / "include" / "SYS" / "TYPES.H").write_text("types", encoding="utf-8")
        (self.sdk / "lib" / "LIBETC.LIB").write_bytes(
            b"LIB\x01" + entry("PAD", ["PadInit"], b"LNK\x02pad")
            + entry("BAD", ["Bad"], b"LNK\x02bad"))
        self.parser = self.dir / "psyq-obj-parser.exe"
        self.parser.write_bytes(b"v1")
        self.out = self.dir / "out"

    def convert(self):
        with mock.patch.object(psyq, "_convert_one", side_effect=fake_parser) as parse, \
                mock.patch.object(psyq.subprocess, "run", side_effect=fake_ar):
            convert(self.sdk, self.parser, "ar", self.out)
        return parse.call_count

    def test_archives_what_converts_and_lists_the_rest(self):
        self.convert()
        self.assertEqual((self.out / "lib" / "libetc.a").read_text(encoding="utf-8"), "pad.o")
        self.assertEqual((self.out / "skipped.txt").read_text(encoding="utf-8"),
                         "LIBETC.LIB BAD: Unknown expression type 54\n")

    def test_copies_headers_with_lowercase_names(self):
        self.convert()
        self.assertEqual((self.out / "include" / "libetc.h").read_text(encoding="utf-8"), "etc")
        self.assertTrue((self.out / "include" / "sys" / "types.h").is_file())

    def test_converts_once(self):
        self.assertEqual(self.convert(), 2)
        self.assertEqual(self.convert(), 0)

    def test_converts_again_for_another_parser(self):
        self.convert()
        self.parser.write_bytes(b"version 2")
        self.assertEqual(self.convert(), 2)

    def test_needs_libraries(self):
        (self.sdk / "lib" / "LIBETC.LIB").unlink()
        with self.assertRaisesRegex(PsyqError, "no .LIB files"):
            self.convert()


if __name__ == "__main__":
    unittest.main()
