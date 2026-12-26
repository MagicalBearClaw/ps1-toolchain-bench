import tempfile
import unittest
from pathlib import Path
from unittest import mock

from ps1bench import cli
from ps1bench.build import Build
from ps1bench.config import TestSpec
from ps1bench.emulator import RunResult

HAZARD = "f (.text): load delay: 0: lw $2,0($4); 4: addu $3,$2,$0"


class FakeToolchain:
    def __init__(self, name, zig_objects=()):
        self.name, self.zig_objects = name, list(zig_objects)

    def build(self, spec, opt, out):
        out.mkdir(parents=True)
        return Build(out / "test.elf", c_objects=[out / "00-main.o"],
                     zig_objects=self.zig_objects)


class ScanTargetsTest(unittest.TestCase):
    def built(self, zig=(), clang=()):
        return Build(Path("t.elf"), c_objects=[Path("main.o")], zig_objects=list(zig),
                     clang_objects=list(clang))

    def test_ours_scan_the_whole_elf(self):
        for name in ("clang", "gcc-rt", "gcc-zig"):
            with self.subTest(name):
                self.assertEqual(cli.scan_targets(name, self.built()), [Path("t.elf")])

    def test_gcc_scans_only_zig_objects(self):
        self.assertEqual(cli.scan_targets("gcc", self.built()), [])
        self.assertEqual(cli.scan_targets("gcc", self.built([Path("z.o")])), [Path("z.o")])

    def test_gcc_scans_the_objects_clang_built(self):
        self.assertEqual(cli.scan_targets("gcc", self.built([Path("z.o")], [Path("c.o")])),
                         [Path("z.o"), Path("c.o")])


class RunTestHazardTest(unittest.TestCase):
    """A variant whose code has a hazard fails even when its output is right."""

    def run_test(self, toolchains, found, allow=()):
        spec = TestSpec(name="micro/t", dir=Path("."), sources=[Path("main.c")], runtime="nugget",
                        exit_code=0, timeout=60, thresholds={"text": 5, "data": 5, "cycles": 5},
                        toolchains=tuple(tc.name for tc in toolchains), hazard_allow=allow)
        spec.expected_stdout = "ok\n"
        scanned = []

        def check_file(objdump, path):
            scanned.append(path.name)
            return 10, list(found.get(path.name, []))

        result = RunResult(stdout="ok\n", exit_code=0, cycles=100, error=None, raw="", frame=None)
        with tempfile.TemporaryDirectory() as d, \
                mock.patch.object(cli, "ROOT", Path(d)), \
                mock.patch.object(cli, "_emulate", return_value=result), \
                mock.patch.object(cli.codestats, "measure") as measure, \
                mock.patch.object(cli, "section_sizes", return_value={"text": 4}), \
                mock.patch.object(cli.hazards, "check_file", side_effect=check_file):
            measure.return_value.as_dict.return_value = {}
            tools = mock.Mock(gcc_prefix="mipsel-none-elf-")
            res = cli.run_test(spec, ["-O2"], toolchains, tools, False)
        return res, scanned

    def test_hazard_fails_the_variant(self):
        res, scanned = self.run_test([FakeToolchain("gcc"), FakeToolchain("clang")],
                                     {"test.elf": [HAZARD]})
        self.assertEqual(res.status, "FAIL")
        self.assertIn(f"clang: hazard: {HAZARD}", res.opts[0].problems)
        self.assertEqual(scanned, ["test.elf"])  # gcc has no Zig objects: not scanned

    def test_clean_build_passes(self):
        res, _ = self.run_test([FakeToolchain("clang")], {})
        self.assertEqual(res.status, "PASS")

    def test_allowed_function_passes(self):
        res, _ = self.run_test([FakeToolchain("clang")], {"test.elf": [HAZARD]}, allow=("f",))
        self.assertEqual(res.status, "PASS")

    def test_zig_code_in_the_gcc_variant_is_scanned(self):
        res, scanned = self.run_test([FakeToolchain("gcc", [Path("01-z.o")])],
                                     {"01-z.o": [HAZARD]})
        self.assertEqual(scanned, ["01-z.o"])
        self.assertIn(f"gcc: hazard: {HAZARD}", res.opts[0].problems)


if __name__ == "__main__":
    unittest.main()
