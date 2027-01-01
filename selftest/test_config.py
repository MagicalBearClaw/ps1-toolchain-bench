import tempfile
import unittest
from pathlib import Path
from unittest import mock

from ps1bench import config
from ps1bench.build import Clang, GccRt, Unavailable
from ps1bench.config import (DEFAULT_OPTS, TOOLCHAINS, ConfigError, Tools, load_test,
                             load_tools)


def spec(toml):
    with tempfile.TemporaryDirectory() as d, mock.patch.object(config, "ROOT", Path(d)):
        test = Path(d) / "micro" / "t"
        test.mkdir(parents=True)
        (test / "main.c").write_text("")
        (test / "test.toml").write_text(toml)
        return load_test(test)


class ToolchainsTest(unittest.TestCase):
    def test_default_is_every_toolchain(self):
        self.assertEqual(spec("").toolchains, TOOLCHAINS)

    def test_selects_toolchains(self):
        self.assertEqual(spec('toolchains = ["gcc-rt", "clang"]').toolchains, ("gcc-rt", "clang"))

    def test_rejects_unknown_and_empty(self):
        for toml in ('toolchains = ["msvc"]', "toolchains = []"):
            with self.subTest(toml), self.assertRaises(ConfigError):
                spec(toml)


class FormatsTest(unittest.TestCase):
    def test_default_is_none(self):
        self.assertEqual(spec("").formats, ())

    def test_selects_formats(self):
        self.assertEqual(spec('formats = ["cpe", "bin"]').formats, ("cpe", "bin"))

    def test_rejects_unknown(self):
        with self.assertRaises(ConfigError):
            spec('formats = ["iso"]')


class OptsTest(unittest.TestCase):
    def test_default(self):
        self.assertEqual(spec("").opts, DEFAULT_OPTS)

    def test_selects_levels_with_or_without_the_dash(self):
        self.assertEqual(spec('opts = ["O0", "-Osafe"]').opts, ("-O0", "-Osafe"))

    def test_rejects_empty(self):
        with self.assertRaises(ConfigError):
            spec("opts = []")


class CflagsTest(unittest.TestCase):
    def test_default_is_none(self):
        self.assertEqual((spec("").include, spec("").cflags), ((), ()))

    def test_include_dirs_are_relative_to_the_test(self):
        s = spec('include = ["port", "."]\ncflags = ["-std=gnu89", "-DTIME"]')
        self.assertEqual(s.include, (s.dir / "port", s.dir))
        self.assertEqual(s.cflags, ("-std=gnu89", "-DTIME"))

    def test_rejects_a_string(self):
        for toml in ('cflags = "-DTIME"', 'include = "port"'):
            with self.subTest(toml), self.assertRaises(ConfigError):
                spec(toml)


class StdoutIgnoreTest(unittest.TestCase):
    def test_default_keeps_everything(self):
        self.assertEqual(spec("").comparable("a\nb\n"), "a\nb\n")

    def test_drops_matching_lines(self):
        s = spec('stdout_ignore = ["^Total ticks", "version"]')
        self.assertEqual(s.comparable("Total ticks : 5\ncrc : 0x1\nCompiler version : x\n"),
                         "crc : 0x1\n")

    def test_none_stays_none(self):
        self.assertIsNone(spec('stdout_ignore = ["x"]').comparable(None))

    def test_applies_to_expected_txt(self):
        with tempfile.TemporaryDirectory() as d, mock.patch.object(config, "ROOT", Path(d)):
            test = Path(d) / "suites" / "t"
            test.mkdir(parents=True)
            (test / "main.c").write_text("")
            (test / "test.toml").write_text('stdout_ignore = ["^ticks"]')
            (test / "expected.txt").write_text("ticks 9\nok\n")
            self.assertEqual(load_test(test).expected_stdout, "ok\n")

    def test_rejects_a_bad_pattern(self):
        for toml in ('stdout_ignore = ["("]', 'stdout_ignore = "x"'):
            with self.subTest(toml), self.assertRaises(ConfigError):
                spec(toml)


class HazardAllowTest(unittest.TestCase):
    def test_default_is_none(self):
        self.assertEqual(spec("").hazard_allow, ())

    def test_lists_function_names(self):
        self.assertEqual(spec('hazard_allow = ["hz_old_*", "_start"]').hazard_allow,
                         ("hz_old_*", "_start"))

    def test_rejects_a_string(self):
        with self.assertRaises(ConfigError):
            spec('hazard_allow = "_start"')


class CrossTest(unittest.TestCase):
    def spec(self, toml):
        with tempfile.TemporaryDirectory() as d, mock.patch.object(config, "ROOT", Path(d)):
            test = Path(d) / "micro" / "t"
            test.mkdir(parents=True)
            for name in ("main.c", "callee.c", "asm.s"):
                (test / name).write_text("")
            (test / "test.toml").write_text(toml)
            return load_test(test), test

    def test_default_is_none(self):
        self.assertEqual(self.spec("")[0].cross, ())

    def test_lists_sources_relative_to_the_test(self):
        t, test = self.spec('cross = ["callee.c"]')
        self.assertEqual(t.cross, (test / "callee.c",))

    def test_rejects_a_file_that_is_not_a_c_source_of_the_test(self):
        for toml in ('cross = ["other.c"]', 'cross = ["asm.s"]',
                     'sources = ["main.c"]\ncross = ["callee.c"]', 'cross = "callee.c"'):
            with self.subTest(toml), self.assertRaises(ConfigError):
                self.spec(toml)


class PsyqSpecTest(unittest.TestCase):
    def spec(self, toml):
        with tempfile.TemporaryDirectory() as d, mock.patch.object(config, "ROOT", Path(d)):
            test = Path(d) / "examples" / "t"
            test.mkdir(parents=True)
            (test / "main.c").write_text("")
            (test / "test.toml").write_text(toml)
            return load_test(test)

    def test_default_is_none(self):
        self.assertEqual(self.spec("").psyq, ())

    def test_lists_libraries_by_short_name(self):
        self.assertEqual(self.spec('psyq = ["etc", "gpu"]').psyq, ("etc", "gpu"))

    def test_rejects_other_names(self):
        for toml in ('psyq = "etc"', 'psyq = ["libetc.a"]', 'psyq = ["-lgpu"]', 'psyq = ["ETC"]'):
            with self.subTest(toml), self.assertRaises(ConfigError):
                self.spec(toml)


class PsyqToolsTest(unittest.TestCase):
    def load(self, extra):
        with tempfile.TemporaryDirectory() as d:
            path = Path(d) / "tools.toml"
            path.write_text('[gcc]\nprefix = "p-"\n[pcsx-redux]\nexe = "x"\nbios = "b"\n' + extra)
            return load_tools(path)

    def test_optional(self):
        tools = self.load("")
        self.assertIsNone(tools.psyq_sdk)
        self.assertIsNone(tools.psyq_parser)

    def test_reads_sdk_and_parser(self):
        tools = self.load('[psyq]\nsdk = "G:/sdk"\nparser = "G:/p.exe"\n')
        self.assertEqual(tools.psyq_sdk, Path("G:/sdk"))
        self.assertEqual(tools.psyq_parser, Path("G:/p.exe"))


class MkpsxisoToolsTest(PsyqToolsTest):
    def test_optional(self):
        self.assertIsNone(self.load("").mkpsxiso)

    def test_reads_exe(self):
        self.assertEqual(self.load('[mkpsxiso]\nexe = "G:/m.exe"\n').mkpsxiso, Path("G:/m.exe"))

    def test_reads_license(self):
        tools = self.load('[mkpsxiso]\nexe = "m.exe"\nlicense = "G:/LICENSEA.DAT"\n')
        self.assertEqual(tools.mkpsxiso_license, Path("G:/LICENSEA.DAT"))
        self.assertIsNone(self.load('[mkpsxiso]\nexe = "m.exe"\n').mkpsxiso_license)

    test_reads_sdk_and_parser = None


class BuiltinsTest(unittest.TestCase):
    def tools(self, clang_bin):
        return Tools(gcc_prefix="", pcsx_exe=Path(), bios=Path(), clang_bin=clang_bin)

    def test_finds_the_library_next_to_clang(self):
        with tempfile.TemporaryDirectory() as d:
            lib = Path(d) / "lib/clang/22/lib/mipsel-sony-psx/libclang_rt.builtins.a"
            lib.parent.mkdir(parents=True)
            lib.write_bytes(b"")
            self.assertEqual(self.tools(Path(d) / "bin").clang_builtins, lib)

    def test_gcc_rt_is_unavailable_without_it(self):
        with tempfile.TemporaryDirectory() as d:
            for clang_bin in (None, Path(d) / "bin"):
                with self.subTest(clang_bin), self.assertRaises(Unavailable):
                    GccRt(self.tools(clang_bin)).check_available()

    def test_clang_is_unavailable_without_it(self):
        with tempfile.TemporaryDirectory() as d:
            for clang_bin in (None, Path(d) / "bin"):
                with self.subTest(clang_bin), self.assertRaises(Unavailable):
                    Clang(self.tools(clang_bin)).check_available()


class FramesTest(unittest.TestCase):
    def test_default_runs_until_the_program_exits(self):
        s = spec("")
        self.assertIsNone(s.frames)
        self.assertEqual(s.exit_code, 0)

    def test_frames_expects_the_probe_exit_code(self):
        s = spec("frames = 120")
        self.assertEqual(s.frames, 120)
        self.assertEqual(s.exit_code, config.FRAMES_EXIT_CODE)

    def test_rejects_non_positive_and_non_integer(self):
        for toml in ("frames = 0", "frames = -3", 'frames = "60"', "frames = 1.5", "frames = true"):
            with self.subTest(toml), self.assertRaises(ConfigError):
                spec(toml)

    def test_counts_vsyncs_by_default(self):
        self.assertIsNone(spec("frames = 60").frame_call)

    def test_counts_calls_of_a_function(self):
        self.assertEqual(spec('frames = 100\nframe_call = "GPD_PlayFrame"').frame_call,
                         "GPD_PlayFrame")

    def test_frame_call_needs_frames(self):
        for toml in ('frame_call = "GPD_PlayFrame"', "frames = 5\nframe_call = 3",
                     'frames = 5\nframe_call = ""'):
            with self.subTest(toml), self.assertRaises(ConfigError):
                spec(toml)

    def test_rejects_an_exit_code_with_frames(self):
        # The probe, not the program, decides the exit code.
        with self.assertRaises(ConfigError):
            spec("frames = 60\nexit_code = 3")


if __name__ == "__main__":
    unittest.main()


class DefaultSourcesTest(unittest.TestCase):
    def test_default_sources_include_cpp(self):
        with tempfile.TemporaryDirectory() as d, mock.patch.object(config, "ROOT", Path(d)):
            test = Path(d) / "examples" / "t"
            test.mkdir(parents=True)
            for name in ("main.cpp", "a.c", "notes.txt"):
                (test / name).write_text("")
            (test / "test.toml").write_text("")
            self.assertEqual([p.name for p in load_test(test).sources], ["a.c", "main.cpp"])
