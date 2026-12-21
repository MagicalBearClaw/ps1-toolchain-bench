import unittest

from ps1bench.report import render_against, render_run


def variant(toolchain, text=1000, cycles=5000, nops=10, slots=8, filled=6, load_nops=3):
    return {"toolchain": toolchain, "opt": "-O2", "built": True, "stdout": "", "exit_code": 0,
            "cycles": cycles, "sizes": {"text": text, "data": 0, "bss": 0}, "error": None,
            "formats": [],
            "code": {"instructions": text // 4, "nops": nops, "delay_slots": slots,
                     "filled_slots": filled, "load_nops": load_nops, "hilo_nops": 0,
                     "functions": 3, "frames": 1}}


def result(name="micro/x", opt="-O2", gcc=None, clang=None):
    gcc = gcc or variant("gcc")
    clang = clang or variant("clang", text=1100, cycles=5500, nops=14, filled=4)
    return {"name": name, "status": "PASS", "skipped": [],
            "opts": [{"opt": opt, "variants": [gcc, clang], "problems": [],
                      "comparison": {"deltas": {"text": 10.0, "data": 0.0, "cycles": 10.0},
                                     "over_threshold": [], "problems": []}}]}


def row(markdown, test):
    return [line for line in markdown.splitlines() if line.startswith(f"| {test} |")]


class RenderRunTest(unittest.TestCase):
    def test_code_table(self):
        sizes, code = row(render_run([result()]), "micro/x")
        self.assertIn("| +10.0% |", sizes)
        self.assertEqual(code, "| micro/x | -O2 | 250 / 275 | 10 / 14 | 75% / 50% | 3 / 3 | 0 / 0 | 1 / 1 |")

    def test_baseline_without_frame_counts(self):
        old = result()
        for v in old["opts"][0]["variants"]:
            del v["code"]["functions"], v["code"]["frames"]
        _, code = row(render_run([old]), "micro/x")
        self.assertTrue(code.endswith("| 0 / 0 | – / – |"), code)

    def test_variant_without_code_metrics(self):
        old = result()
        for v in old["opts"][0]["variants"]:
            del v["code"]
        _, code = row(render_run([old]), "micro/x")
        self.assertEqual(code, "| micro/x | -O2 | – / – | – / – | – / – | – / – | – / – | – / – |")


class RuntimeTableTest(unittest.TestCase):
    def test_runtime_libraries_against_libgcc(self):
        r = result()
        r["opts"][0]["variants"] += [variant("gcc-rt", cycles=6000), variant("gcc-zig", cycles=4000)]
        md = render_run([r, result(name="micro/y")])
        section = md.split("## Runtime libraries")[1]
        self.assertIn("| micro/x | -O2 | 5,000 | +20.0% | -20.0% |", section)
        self.assertNotIn("micro/y", section)


class RenderAgainstTest(unittest.TestCase):
    def test_since_baseline(self):
        baseline = [result(clang=variant("clang", text=1200, cycles=5500, nops=20))]
        [line] = row(render_against([result()], baseline), "micro/x")
        self.assertTrue(line.endswith("| -100 (-8.3%) | = | -6 (-30.0%) |"), line)

    def test_new_test(self):
        [line] = row(render_against([result()], [result(opt="-Os")]), "micro/x")
        self.assertTrue(line.endswith("| new | new | new |"), line)


if __name__ == "__main__":
    unittest.main()
