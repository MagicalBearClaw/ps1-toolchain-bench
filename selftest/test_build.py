import tempfile
import unittest
from pathlib import Path

from ps1bench.build import (EXE_HEADER_SIZE, Clang, Gcc, GccRt, GccZig, Unavailable, c_opt,
                            check_bin, zig_cmd)
from ps1bench.config import Tools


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


class ZigCmdTest(unittest.TestCase):
    def cmd(self, opt, zig_exe=Path("zig.exe")):
        tools = Tools(gcc_prefix="", pcsx_exe=Path(), bios=Path(), clang_bin=None, zig_exe=zig_exe)
        return zig_cmd(tools, Path("t.zig"), Path("t.o"), opt)

    def test_maps_the_level_to_a_mode(self):
        for opt, mode in (("-O0", "Debug"), ("-Osafe", "ReleaseSafe"),
                          ("-Os", "ReleaseSmall"), ("-O2", "ReleaseFast")):
            with self.subTest(opt):
                cmd = self.cmd(opt)
                self.assertEqual(cmd[cmd.index("-O") + 1], mode)

    def test_root_module_comes_first_and_can_import_bench(self):
        cmd = self.cmd("-Os")
        modules = [a for a in cmd if a.startswith("-M")]
        self.assertEqual(modules[0], "-Mroot=t.zig")
        self.assertTrue(modules[1].startswith("-Mbench="))
        self.assertLess(cmd.index("--dep"), cmd.index(modules[0]))

    def test_c_code_uses_o2_in_safe_mode(self):
        self.assertEqual([c_opt(o) for o in ("-O0", "-Osafe", "-O2")], ["-O0", "-O2", "-O2"])

    def test_unavailable_without_zig_or_mode(self):
        with self.assertRaises(Unavailable):
            self.cmd("-Os", zig_exe=None)
        with self.assertRaises(Unavailable):
            self.cmd("-O1")


class CompileCmdTest(unittest.TestCase):
    """A test's own options: cflags after the defaults, so -std= or -O
    overrides them; include directories for C and assembly (.incbin)."""
    tools = Tools(gcc_prefix="", pcsx_exe=Path(), bios=Path(), clang_bin=Path("bin"))

    def cmd(self, tc, src):
        return tc.compile_cmd(Path(src), Path("t.o"), "-O2", (Path("inc"),), ("-std=gnu89",))

    def test_c_flags_follow_the_defaults(self):
        for tc in (Gcc(self.tools), Clang(self.tools)):
            with self.subTest(tc.name):
                cmd = self.cmd(tc, "t.c")
                self.assertGreater(cmd.index("-std=gnu89"), cmd.index("-O2"))
                self.assertLess(cmd.index("-std=gnu89"), cmd.index("-c"))
                self.assertIn(f"-I{Path('inc')}", cmd)

    def test_assembly_gets_the_include_dirs_only(self):
        for tc in (Gcc(self.tools), Clang(self.tools)):
            with self.subTest(tc.name):
                cmd = self.cmd(tc, "t.s")
                self.assertNotIn("-std=gnu89", cmd)
                self.assertIn(f"-I{Path('inc')}", cmd)


class CrossTest(unittest.TestCase):
    """A cross source is built by the other C compiler, so objects from GCC
    and clang call each other in one program."""
    tools = Tools(gcc_prefix="", pcsx_exe=Path(), bios=Path(), clang_bin=Path("bin"))

    def test_gcc_variants_build_it_with_clang(self):
        for tc in (Gcc(self.tools), GccRt(self.tools), GccZig(self.tools)):
            with self.subTest(tc.name):
                self.assertEqual(tc.cross_compiler().name, "clang")

    def test_clang_builds_it_with_gcc(self):
        self.assertEqual(Clang(self.tools).cross_compiler().name, "gcc")

    def test_gcc_needs_clang_for_it(self):
        tools = Tools(gcc_prefix="", pcsx_exe=Path(), bios=Path(), clang_bin=None)
        with self.assertRaises(Unavailable):
            Gcc(tools).cross_compiler().check_available()


if __name__ == "__main__":
    unittest.main()
