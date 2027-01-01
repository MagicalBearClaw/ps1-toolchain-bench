import struct
import tempfile
import unittest
from pathlib import Path

from ps1bench.disc import (LAUNCHER_BASE, DiscError, Entry, check_fits, iso_xml, manifest_c,
                           parse_summary, printf_sources, system_cnf, unknown_conversions)
from ps1bench.emulator import run_iso
from ps1bench.elfinfo import memory_end
from ps1bench.config import ROOT, TestSpec, Tools
from unittest import mock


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


class BuildLauncherTest(unittest.TestCase):
    """The launcher is built with GCC, the reference toolchain, and linked in
    its own region above the tests."""

    def test_build_launcher_cmds(self):
        from ps1bench.disc import build_launcher
        tools = Tools(gcc_prefix="mipsel-none-elf-", pcsx_exe=Path(), bios=Path(), clang_bin=None)
        cmds = []
        with tempfile.TemporaryDirectory(dir=Path(__file__).parent) as d, \
                mock.patch("ps1bench.disc._run", lambda cmd, log, env=None: cmds.append(cmd)):
            exe = build_launcher(tools, "/* manifest */", Path(d))
            self.assertEqual((Path(d) / "manifest.c").read_text(), "/* manifest */")
            self.assertEqual(exe.name, "launcher.ps-exe")
        link = next(c for c in cmds if any(a.endswith("launcher.elf") for a in c) and "-c" not in c)
        self.assertEqual(Path(link[0]).name, "mipsel-none-elf-gcc")
        self.assertIn("-Wl,--defsym,TLOAD_ADDR=0x801c0000", link)
        self.assertIn("-Wl,--defsym,_sp=0x801eff00", link)
        compiled = {Path(c[-1]).name for c in cmds if "-c" in c}
        self.assertTrue({"manifest.c", "main.c", "run.s", "hooks.c", "printf.c", "screen.c",
                         "pad.c"} <= compiled)
        objs = [a for a in link if a.endswith(".o")]
        self.assertTrue(objs[0].endswith("run.o"), "run.s holds the return vector: first")


class ImageTest(unittest.TestCase):
    def test_system_cnf(self):
        self.assertEqual(system_cnf(),
                         "BOOT=cdrom:\\LAUNCH.EXE;1\r\nTCB=4\r\nEVENT=10\r\nSTACK=801EFF00\r\n")

    def test_iso_xml_directories(self):
        """The BIOS reads one sector of a directory, about 30 names: tests go
        in subdirectories of DIR_FILES."""
        xml = iso_xml(["D0\\T000.EXE", "D0\\T001.EXE", "D1\\T020.EXE", "PROBE.EXE"],
                      Path("out/ps1bench.bin"))
        self.assertIn('<dir name="D0" source=', xml)
        d0 = xml.split('<dir name="D0"')[1].split("</dir>")[0]
        self.assertIn('name="T000.EXE"', d0)
        self.assertIn('name="T001.EXE"', d0)
        self.assertNotIn("T020", d0)
        self.assertIn('name="T020.EXE"', xml.split('<dir name="D1"')[1].split("</dir>")[0])

    def test_disc_name(self):
        from ps1bench.disc import DIR_FILES, disc_name
        self.assertEqual(disc_name(0), "D0\\T000.EXE")
        self.assertEqual(disc_name(DIR_FILES), "D1\\T020.EXE")

    def test_iso_xml_order(self):
        xml = iso_xml(["T000.EXE", "T001.EXE", "PROBE.EXE"], Path("out/ps1bench.bin"))
        names = [line.split('name="')[1].split('"')[0] for line in xml.splitlines()
                 if "<file " in line]
        self.assertEqual(names, ["SYSTEM.CNF", "LAUNCH.EXE", "T000.EXE", "T001.EXE", "PROBE.EXE"])
        self.assertIn('image_name="ps1bench.bin"', xml)
        self.assertIn('cue_sheet="ps1bench.cue"', xml)
        self.assertNotIn("<license", xml)

    def test_iso_xml_license(self):
        xml = iso_xml([], Path("out/ps1bench.bin"), Path("G:/sdk/LICENSEA.DAT"))
        self.assertIn(f'<license file="{Path("G:/sdk/LICENSEA.DAT")}"/>', xml)
        self.assertLess(xml.index("<license"), xml.index("<directory_tree"))


TTY = """\
[ 12.3] some emulator log line
ps1bench disc Dec 27 2026 BIOS 19951204
running hazard/hilo gcc -O2
hazard/hilo gcc -O2 PASS
running hazard/hilo clang -O2
hazard/hilo clang -O2 FAIL line 3
  got:  mflo 00000003
  want: mflo 00000004
running iso/canary gcc -O2
canary PASS
running iso/probe gcc -O2
probe: H4 mflo;mult  00000023 [corrupt]
1/2 PASS
"""


class SummaryTest(unittest.TestCase):
    def test_parse_summary(self):
        s = parse_summary(TTY)
        self.assertEqual((s.passed, s.total), (1, 2))
        self.assertEqual(s.results, {"hazard/hilo gcc -O2": "PASS",
                                     "hazard/hilo clang -O2": "FAIL line 3",
                                     "canary": "PASS"})
        self.assertEqual(s.running, ["hazard/hilo gcc -O2", "hazard/hilo clang -O2",
                                     "iso/canary gcc -O2", "iso/probe gcc -O2"])
        self.assertEqual(s.probe, ["H4 mflo;mult  00000023 [corrupt]"])

    def test_no_total_when_it_never_finished(self):
        s = parse_summary("running hazard/hilo gcc -O2\n")
        self.assertIsNone(s.total)


class CheckSummaryTest(unittest.TestCase):
    entries = [Entry("hazard/hilo", "gcc -O2", "T000.EXE", "", 0),
               Entry("iso/canary", "gcc -O2", "CANARY.EXE", "canary?\n", 0, "canary"),
               Entry("iso/probe", "gcc -O2", "PROBE.EXE", "", 0, "probe")]
    good = ("running hazard/hilo gcc -O2\nhazard/hilo gcc -O2 PASS\n"
            "running iso/canary gcc -O2\ncanary PASS\nrunning iso/probe gcc -O2\n1/1 PASS\n")

    def test_all_passed(self):
        from ps1bench.disc import check_summary
        self.assertEqual(check_summary(self.entries, parse_summary(self.good), 0), [])

    def test_failure_canary_and_exit_code(self):
        from ps1bench.disc import check_summary
        tty = self.good.replace("gcc -O2 PASS", "gcc -O2 FAIL line 2").replace(
            "canary PASS", "canary FAIL").replace("1/1", "0/1")
        problems = check_summary(self.entries, parse_summary(tty), 1)
        self.assertIn("hazard/hilo gcc -O2: FAIL line 2", problems)
        self.assertIn("canary: FAIL (the launcher did not see a wrong output)", problems)
        self.assertIn("the emulator exited with 1", problems)

    def test_probe_failure(self):
        from ps1bench.disc import check_summary
        tty = self.good.replace("running iso/probe gcc -O2\n",
                                "running iso/probe gcc -O2\nprobe FAIL load\n")
        self.assertIn("probe: FAIL load", check_summary(self.entries, parse_summary(tty), 0))

    def test_never_finished(self):
        from ps1bench.disc import check_summary
        problems = check_summary(self.entries, parse_summary("running hazard/hilo gcc -O2\n"),
                                 None)
        self.assertIn("the launcher stopped during hazard/hilo gcc -O2", problems)


class RunIsoTest(unittest.TestCase):
    def test_run_iso_cmd(self):
        calls = []

        def fake(cmd, **kw):
            calls.append(cmd)
            return mock.Mock(returncode=0, stdout=b"1/1 PASS\n", stderr=b"")

        with mock.patch("ps1bench.emulator.subprocess.run", fake):
            r = run_iso(Path("pcsx.exe"), Path("bios.bin"), Path("d/ps1bench.cue"), 60)
        cmd = calls[0]
        self.assertEqual(cmd[cmd.index("-iso") + 1], str(Path("d/ps1bench.cue")))
        self.assertNotIn("-loadexe", cmd)
        self.assertIn("-testmode", cmd)
        self.assertEqual((r.exit_code, r.stdout), (0, "1/1 PASS\n"))


if __name__ == "__main__":
    unittest.main()


class PrintfSourcesTest(unittest.TestCase):
    def test_c_and_cpp_sources_are_checked(self):
        spec = TestSpec(name="t", dir=Path("t"), runtime="nugget", exit_code=0, timeout=1,
                        thresholds={}, sources=[Path("t/a.c"), Path("t/b.cpp"), Path("t/c.s"),
                                                Path("t/d.zig")])
        found = printf_sources([spec])
        self.assertIn(Path("t/a.c"), found)
        self.assertIn(Path("t/b.cpp"), found)
        self.assertNotIn(Path("t/c.s"), found)
        self.assertNotIn(Path("t/d.zig"), found)
