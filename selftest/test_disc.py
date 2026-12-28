import struct
import tempfile
import unittest
from pathlib import Path

from ps1bench.disc import (LAUNCHER_BASE, DiscError, Entry, check_fits, manifest_c,
                           unknown_conversions)
from ps1bench.elfinfo import memory_end


def elf_with_segments(segments: list[tuple[int, int, int]]) -> bytes:
    """A little-endian ELF32 file with these (p_type, p_vaddr, p_memsz) program headers."""
    phoff = 52
    header = b"\x7fELF" + bytes([1, 1, 1]) + bytes(9) + struct.pack(
        "<HHIIIIIHHHHHH", 2, 8, 1, 0, phoff, 0, 0, 52, 32, len(segments), 40, 0, 0)
    phdrs = b"".join(struct.pack("<8I", t, 0, vaddr, vaddr, 0, memsz, 7, 4)
                     for t, vaddr, memsz in segments)
    return header + phdrs


class ManifestTest(unittest.TestCase):
    def entry(self, **kw):
        fields = dict(test="hazard/hilo", variant="gcc -O2", exe="T000.EXE", expected="ok\n",
                      exit_code=0)
        fields.update(kw)
        return Entry(**fields)

    def test_manifest_escapes(self):
        src = manifest_c([self.entry(expected='a"b\\c\n\xe9')])
        self.assertIn('"a\\"b\\\\c\\n\\303\\251"', src)  # UTF-8, as expected.txt is
        self.assertIn("const int disc_count = 1;", src)

    def test_manifest_paths(self):
        src = manifest_c([self.entry(), self.entry(exe="T001.EXE", kind="canary")])
        self.assertIn('"cdrom:\\\\T000.EXE;1"', src)
        self.assertIn('"cdrom:\\\\T001.EXE;1"', src)
        self.assertIn("DISC_CANARY", src)
        self.assertIn("const int disc_count = 2;", src)

    def test_manifest_splits_long_text(self):
        src = manifest_c([self.entry(expected="x" * 500)])
        self.assertTrue(all(len(line) < 120 for line in src.splitlines()))
        self.assertEqual(src.count("x"), 500)


class ConversionsTest(unittest.TestCase):
    def found(self, text: str) -> list[str]:
        with tempfile.TemporaryDirectory(dir=Path(__file__).parent) as d:
            src = Path(d) / "t.c"
            src.write_text(text, encoding="utf-8")
            return unknown_conversions([src])

    def test_unknown_conversion(self):
        found = self.found('int x;\nvoid f(void) { printf("%ld\\n", 1L); }\n')
        self.assertEqual(len(found), 1)
        self.assertRegex(found[0], r"t\.c:2: %ld$")

    def test_known_conversions(self):
        self.assertEqual(self.found('printf("%08x %-12s %d %% %u %c %02x %s\\n");\n'), [])

    def test_ignores_text_outside_string_literals(self):
        self.assertEqual(self.found("int y = a %lf;\n"), [])


class FitsTest(unittest.TestCase):
    def test_fits_rejects_overlap(self):
        with self.assertRaisesRegex(DiscError, r"hazard/hilo gcc -O2 ends at 0x801c0001"):
            check_fits(LAUNCHER_BASE + 1, "hazard/hilo", "gcc -O2")

    def test_fits_up_to_the_launcher(self):
        check_fits(LAUNCHER_BASE, "hazard/hilo", "gcc -O2")

    def test_memory_end_is_the_highest_loaded_byte(self):
        with tempfile.TemporaryDirectory(dir=Path(__file__).parent) as d:
            elf = Path(d) / "t.elf"
            elf.write_bytes(elf_with_segments([(1, 0x80010000, 0x100), (1, 0x80020000, 0x20),
                                               (0x70000000, 0x90000000, 0x10)]))
            self.assertEqual(memory_end(elf), 0x80020020)


if __name__ == "__main__":
    unittest.main()
