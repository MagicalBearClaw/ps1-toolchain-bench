import unittest

from ps1bench import abigen
from ps1bench.config import load_test


class GeneratedTest(unittest.TestCase):
    def test_checked_in_files_are_current(self):
        # Run `python -I bench.py abi-gen` after changing ps1bench/abigen.py.
        for name, text in abigen.generate().items():
            with self.subTest(name):
                self.assertEqual((abigen.OUT / name).read_text(encoding="utf-8"), text)

    def test_callee_is_built_by_the_other_compiler(self):
        spec = load_test(abigen.OUT)
        self.assertEqual(spec.cross, (abigen.OUT / "callee.c",))
        self.assertEqual(spec.toolchains, ("gcc", "clang"))

    def test_deterministic(self):
        self.assertEqual(abigen.generate(), abigen.generate())


class RngTest(unittest.TestCase):
    def test_sequence_is_fixed(self):
        # xorshift32, so the output does not change with the Python version.
        rng = abigen.Rng(1)
        self.assertEqual([rng.next() for _ in range(3)], [270369, 67634689, 2647435461])


if __name__ == "__main__":
    unittest.main()
