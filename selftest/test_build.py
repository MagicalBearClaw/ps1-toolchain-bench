import tempfile
import unittest
from pathlib import Path

from ps1bench.build import (CXXFLAGS, EXE_HEADER_SIZE, Clang, Gcc, GccRt, GccZig, Unavailable,
                            c_opt, check_bin, libstdcxx_dirs, psyq_dir, psyq_link_args, zig_cmd)
from ps1bench.config import TestSpec, Tools
from unittest import mock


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



class CxxCompileTest(unittest.TestCase):
    """.cpp sources build as nugget builds psyqo: C++20, no exceptions or RTTI,
    EASTL. clang has no C++ headers of its own for psx and uses GCC's."""

    def gcc_tree(self, d: str, version: str | None = "16.2.0") -> Tools:
        root = Path(d)
        (root / "bin").mkdir()
        if version:
            (root / "mipsel-none-elf" / "include" / "c++" / version / "mipsel-none-elf").mkdir(
                parents=True)
        return Tools(gcc_prefix=str(root / "bin" / "mipsel-none-elf-"), pcsx_exe=Path(),
                     bios=Path(), clang_bin=Path("bin"))

    def test_cpp_uses_gxx_and_psyqo_flags(self):
        with tempfile.TemporaryDirectory() as d:
            tools = self.gcc_tree(d)
            cmd = Gcc(tools).compile_cmd(Path("t.cpp"), Path("t.o"), "-O2", (), ("-DX",))
        self.assertTrue(cmd[0].endswith("mipsel-none-elf-g++"))
        for flag in ("-std=c++20", "-fno-exceptions", "-fno-rtti"):
            self.assertIn(flag, cmd)
        self.assertTrue(any(a.startswith("-I") and a.endswith(str(Path("EASTL/include")))
                            for a in cmd))
        self.assertTrue(any(a.startswith("-I") and a.endswith(str(Path("EABase/include/Common")))
                            for a in cmd))
        self.assertGreater(cmd.index("-DX"), cmd.index("-O2"))

    def test_clang_cpp_uses_gcc_libstdcxx(self):
        with tempfile.TemporaryDirectory() as d:
            tools = self.gcc_tree(d)
            cmd = Clang(tools).compile_cmd(Path("t.cpp"), Path("t.o"), "-O2")
            dirs = libstdcxx_dirs(tools.gcc_prefix)
        self.assertTrue(cmd[0].endswith("clang++"))
        for flag in ("-std=c++20", "-nostdinc++", "-Wno-deprecated-builtins"):
            self.assertIn(flag, cmd)
        self.assertEqual(len(dirs), 2)
        for dir in dirs:
            self.assertEqual(cmd[cmd.index(str(dir)) - 1], "-isystem")

    def test_libstdcxx_dirs(self):
        with tempfile.TemporaryDirectory() as d:
            tools = self.gcc_tree(d)
            base = Path(d) / "mipsel-none-elf" / "include" / "c++" / "16.2.0"
            self.assertEqual(libstdcxx_dirs(tools.gcc_prefix), [base, base / "mipsel-none-elf"])

    def test_libstdcxx_missing_is_unavailable(self):
        with tempfile.TemporaryDirectory() as d:
            tools = self.gcc_tree(d, version=None)
            with self.assertRaises(Unavailable):
                libstdcxx_dirs(tools.gcc_prefix)

    def test_c_gets_no_cxx_flags(self):
        with tempfile.TemporaryDirectory() as d:
            tools = self.gcc_tree(d)
            for tc in (Gcc(tools), Clang(tools)):
                with self.subTest(tc.name):
                    cmd = tc.compile_cmd(Path("t.c"), Path("t.o"), "-O2")
                    self.assertFalse(set(CXXFLAGS) & set(cmd))
                    self.assertNotIn("-nostdinc++", cmd)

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


class PsyqTest(unittest.TestCase):
    """Psy-Q libraries link after the test's objects and before the runtime
    library, in a group: they call each other in every direction."""
    tools = Tools(gcc_prefix="", pcsx_exe=Path(), bios=Path(), clang_bin=Path("bin"))
    libs = psyq_link_args(Path("conv/lib"), ("etc", "gpu"))

    def test_link_args(self):
        self.assertEqual(self.libs, [f"-L{Path('conv/lib')}", "-Wl,--start-group", "-letc",
                                     "-lgpu", "-Wl,--end-group"])

    def test_each_linker_gets_them_before_its_runtime(self):
        for tc, runtime in ((Gcc(self.tools), "-lgcc"), (Clang(self.tools), None)):
            with self.subTest(tc.name):
                cmd = tc.link_cmd(["a.o"], Path("t.elf"), [], "-O2", self.libs)
                at = cmd.index("-letc")
                self.assertGreater(at, cmd.index("a.o"))
                if runtime:
                    self.assertLess(at, cmd.index(runtime))

    def test_unavailable_without_an_sdk(self):
        with self.assertRaisesRegex(Unavailable, "psyq"):
            psyq_dir(self.tools)

    def test_unavailable_without_the_parser(self):
        tools = Tools(gcc_prefix="", pcsx_exe=Path(), bios=Path(), clang_bin=None,
                      psyq_sdk=Path("sdk"))
        with self.assertRaisesRegex(Unavailable, "parser"):
            psyq_dir(tools)


class DiscBuildTest(unittest.TestCase):
    """Disc builds (MIC-40) differ only by BENCH_DISC, which makes bench_exit
    return to the disc's launcher; other builds don't get it."""
    tools = Tools(gcc_prefix="", pcsx_exe=Path(), bios=Path(), clang_bin=Path("bin"),
                  zig_exe=Path("zig.exe"))

    def compiles(self, tc, disc):
        spec = TestSpec(name="t", dir=Path("t"), sources=[Path("t/a.c"), Path("t/b.s")],
                        runtime="none", exit_code=0, timeout=1.0, thresholds={})
        cmds = []
        with mock.patch("ps1bench.build._run", lambda cmd, log, env=None: cmds.append(cmd)), \
                mock.patch.object(type(tc), "check_available", lambda self: None), \
                tempfile.TemporaryDirectory() as d:
            tc.build(spec, "-O2", Path(d), disc=disc)
        return {Path(c[-1]).suffix: c for c in cmds if "-c" in c}

    def test_c_gets_define(self):
        for tc in (Gcc(self.tools), Clang(self.tools)):
            with self.subTest(tc.name):
                self.assertIn("-DBENCH_DISC", self.compiles(tc, True)[".c"])
                self.assertNotIn("-DBENCH_DISC", self.compiles(tc, False)[".c"])

    def test_asm_gets_defsym(self):
        for tc in (Gcc(self.tools), Clang(self.tools)):
            with self.subTest(tc.name):
                self.assertIn("-Wa,--defsym,BENCH_DISC=1", self.compiles(tc, True)[".s"])
                self.assertNotIn("-Wa,--defsym,BENCH_DISC=1", self.compiles(tc, False)[".s"])

    def test_zig_options_module(self):
        from ps1bench.build import INCLUDE
        for disc, name in ((False, "bench_options.zig"), (True, "bench_options_disc.zig")):
            with self.subTest(disc=disc):
                cmd = zig_cmd(self.tools, Path("t.zig"), Path("t.o"), "-O2", disc=disc)
                self.assertIn(f"-Mbench_options={INCLUDE / name}", cmd)
                self.assertLess(cmd.index("--dep", cmd.index("-Mroot=t.zig")),
                                next(i for i, a in enumerate(cmd) if a.startswith("-Mbench=")))
                self.assertEqual(cmd[cmd.index("--dep", cmd.index("-Mroot=t.zig")) + 1],
                                 "bench_options")


if __name__ == "__main__":
    unittest.main()
