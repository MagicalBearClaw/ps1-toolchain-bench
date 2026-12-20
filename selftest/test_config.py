import tempfile
import unittest
from pathlib import Path
from unittest import mock

from ps1bench import config
from ps1bench.build import Clang, GccRt, Unavailable
from ps1bench.config import DEFAULT_OPTS, TOOLCHAINS, ConfigError, Tools, load_test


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


if __name__ == "__main__":
    unittest.main()
