"""Command line: bench run / report / list / runtime / zig-build / hazards / iso."""

import argparse
import datetime
import json
import sys
from pathlib import Path

from . import abigen, codestats, disc, emulator, hazards, report, zigbuild
from .build import (ZIG_MODES, Build, BuildError, Clang, Gcc, GccRt, GccZig, Unavailable,
                    build_zig_runtime, check_bin)
from .compare import FormatRun, Variant, check_formats, check_variant, compare_pair
from .config import (FRAMES_EXIT_CODE, ROOT, ConfigError, discover_tests, load_test, load_tools,
                     opt_flag)
from .elfinfo import section_sizes, symbol_address
from .runtime import check_parity


NOT_USED = "not used by this test"
# Toolchains whose whole program is ours: the fork's compiler-rt or Zig's
# compiler_rt is linked in, and clang also builds crt0 and the C code. In the
# gcc variant, gas pads GCC's code and only the Zig objects are ours.
SCANNED_WHOLE = ("clang", "gcc-rt", "gcc-zig")
BASELINE = ROOT / "baseline"
# What the hardware disc runs when bench iso is given no tests (MIC-40).
ISO_TESTS = ("zig/hello", "hazard", "examples/psyqo-gte", "zig/gte")


def _run_formats(built: Build, spec, tools, out: Path) -> list[FormatRun]:
    runs = []
    for fmt, image in built.images.items():
        if fmt == "bin":
            runs.append(FormatRun(fmt, ran=False,
                                  error=check_bin(image, built.elf.with_suffix(".ps-exe"))))
            continue
        r = _emulate(spec, tools, image, out / f"frame-{fmt}.raw", built.elf)
        (out / f"emulator-{fmt}.log").write_text(r.raw, encoding="utf-8")
        runs.append(FormatRun(fmt, True, spec.comparable(r.stdout), r.exit_code, r.error,
                              r.frame))
    return runs


def _emulate(spec, tools, program: Path, frame_file: Path,
             elf: Path | None = None) -> emulator.RunResult:
    """Run a program; elf is the one with its symbols, when program is not."""
    address = None
    if spec.frame_call:
        address = symbol_address(elf or program, spec.frame_call)
    return emulator.run(tools.pcsx_exe, tools.bios, program, spec.timeout, spec.frames,
                        frame_file, FRAMES_EXIT_CODE, address)


def scan_targets(toolchain: str, built: Build) -> list[Path]:
    """The files of a build that the hazard checker must pass."""
    if toolchain in SCANNED_WHOLE:
        return [built.elf]
    return [*built.zig_objects, *built.clang_objects]


def _hazards_in(toolchain: str, built: Build, spec, tools) -> list[str]:
    problems = []
    for path in scan_targets(toolchain, built):
        _, found = hazards.check_file(tools.gcc_prefix + "objdump", path)
        problems += hazards.allowed(found, spec.hazard_allow)
    return problems


def _build_and_run(toolchain, spec, opt, tools) -> Variant:
    out = ROOT / "build" / spec.name / toolchain.name / opt.lstrip("-")
    try:
        built = toolchain.build(spec, opt, out)
    except BuildError as e:
        (out / "build.log").write_text(e.log, encoding="utf-8")
        return Variant(toolchain.name, opt, built=False,
                       error=f"build failed: {e} (see {out / 'build.log'})")
    result = _emulate(spec, tools, built.elf, out / "frame.raw")
    (out / "emulator.log").write_text(result.raw, encoding="utf-8")
    code = codestats.measure(tools.gcc_prefix + "objdump", built.elf, built.c_objects)
    # A `frames` test runs for a fixed time, so its cycles say nothing.
    cycles = None if spec.frames else result.cycles
    return Variant(toolchain.name, opt, built=True, stdout=spec.comparable(result.stdout),
                   exit_code=result.exit_code, cycles=cycles,
                   sizes=section_sizes(built.elf), error=result.error,
                   formats=_run_formats(built, spec, tools, out), code=code.as_dict(),
                   frame=result.frame, hazards=_hazards_in(toolchain.name, built, spec, tools))


def run_test(spec, opts, toolchains, tools, enforce_thresholds) -> report.TestResult:
    skipped, opt_results = set(), []
    for opt in opts:
        variants, problems = [], []
        for tc in toolchains:
            if tc.name not in spec.toolchains:
                skipped.add(f"{tc.name}: {NOT_USED}")
                continue
            try:
                v = _build_and_run(tc, spec, opt, tools)
            except Unavailable as e:
                skipped.add(f"{tc.name}: {e}")
                continue
            variants.append(v)
            problems += [f"{tc.name}: {p}"
                         for p in check_variant(v, spec.exit_code, spec.expected_stdout,
                                                bool(spec.frames))
                         + check_formats(v)]

        comparison = None
        by_name = {v.toolchain: v for v in variants if v.built and not v.error}
        if "gcc" in by_name and "clang" in by_name:
            comparison = compare_pair(by_name["gcc"], by_name["clang"], spec.thresholds)
            problems += comparison.problems
            if enforce_thresholds:
                problems += [f"{m} over the {spec.thresholds[m]:g}% threshold"
                             for m in comparison.over_threshold]
        opt_results.append(report.OptResult(opt, variants, comparison, problems))

    status = "FAIL" if any(o.problems for o in opt_results) else "PASS"
    return report.TestResult(spec.name, status, opt_results, sorted(skipped))


def _select(names: list[str]) -> list[Path]:
    all_tests = discover_tests()
    if not names:
        return all_tests
    chosen = []
    for n in names:
        n = n.replace("\\", "/").rstrip("/")
        matches = [t for t in all_tests
                   if (rel := t.relative_to(ROOT).as_posix()) == n or rel.startswith(n + "/")]
        if not matches:
            raise ConfigError(f"no test matches {n!r} (see `bench list`)")
        chosen += [m for m in matches if m not in chosen]
    return chosen


def _iso(tools, specs, out: Path, emulate: bool, bios: Path | None = None) -> int:
    try:
        cue, entries = disc.make_disc(tools, specs, out)
    except (disc.DiscError, Unavailable) as e:
        print(f"bench iso: {e}", file=sys.stderr)
        return 2
    except BuildError as e:
        print(f"bench iso: build failed: {e}\n{e.log}", file=sys.stderr)
        return 1
    out.mkdir(parents=True, exist_ok=True)
    tests = sum(e.kind == "test" for e in entries)
    print(f"{cue}: {tests} test programs, the canary and the probe")
    if not emulate:
        return 0
    # Each program as long as bench run gives it, and the boot.
    timeout = 60 + sum(s.timeout for s in specs) * 8
    bios = bios or tools.bios
    print(f"booting it in PCSX-Redux with {bios}")
    result = emulator.run_iso(tools.pcsx_exe, bios, cue, timeout)
    (out / "emulator.log").write_text(result.raw, encoding="utf-8")
    summary = disc.parse_summary(result.stdout)
    for line in summary.probe:
        print(f"probe: {line}")
    problems = disc.check_summary(entries, summary, result.exit_code)
    if result.error:
        problems.insert(0, result.error)
    for prob in problems:
        print(f"FAIL  {prob}")
    if problems:
        print(f"PCSX-Redux log: {out / 'emulator.log'}")
        return 1
    print(f"PASS  {summary.passed}/{summary.total} in PCSX-Redux, canary PASS")
    return 0


def _runtime(tools) -> int:
    if tools.clang_bin is None:
        raise ConfigError("bench runtime needs [clang] bin in tools.toml")
    results = check_parity(tools, ROOT / "build" / "runtime")
    for r in results:
        print(f"{'SAME' if r.same else 'DIFF'}  {r.source}  ({r.report})")
    differ = sum(not r.same for r in results)
    print(f"\n{len(results) - differ} same, {differ} different.")
    return 1 if differ else 0


def _zig_build(tools) -> int:
    missing = [name for name, path in (("zig", tools.zig_exe), ("clang", tools.clang_bin))
               if path is None]
    if missing:
        raise ConfigError(f"bench zig-build needs [{missing[0]}] in tools.toml")
    failed = 0
    for name, problem in zigbuild.check(tools, ROOT / "build" / "zig-build"):
        print(f"{'FAIL' if problem else 'PASS'}  {name}" + (f"\n      {problem}" if problem else ""))
        failed += problem is not None
    return 1 if failed else 0


def _hazards(tools, files: list[Path]) -> int:
    if not files:
        if tools.clang_builtins:
            files.append(tools.clang_builtins)
        if tools.zig_exe:
            files += [build_zig_runtime(tools, opt, ROOT / "build" / "zig-runtime" / opt.lstrip("-"), [])
                      for opt in ZIG_MODES]
        if not files:
            raise ConfigError("bench hazards needs [clang] or [zig] in tools.toml, or files to check")
    failed = 0
    for path in files:
        instructions, problems = hazards.check_file(tools.gcc_prefix + "objdump", path)
        print(f"{'FAIL' if problems else 'PASS'}  {path} ({instructions:,} instructions)")
        for problem in problems:
            print(f"      {problem}")
        failed += bool(problems)
    return 1 if failed else 0


def _latest_report() -> Path:
    runs = sorted((ROOT / "reports").glob("*/report.json"))
    if not runs:
        raise ConfigError("no reports yet: run `bench run` first")
    return runs[-1]


def _report(path: Path | None, save: bool) -> int:
    path = path or _latest_report()
    run = json.loads(path.read_text(encoding="utf-8"))
    if save:
        if failed := [r["name"] for r in run if r["status"] != "PASS"]:
            raise ConfigError(f"{path} has failing tests, not saved: {', '.join(failed)}")
        BASELINE.mkdir(exist_ok=True)
        # The test passed, so its output is expected.txt: leave it out.
        for o in (o for r in run for o in r["opts"]):
            for v in o["variants"]:
                v.pop("stdout", None)
                for f in v["formats"]:
                    f.pop("stdout", None)
        (BASELINE / "report.json").write_text(json.dumps(run, indent=2) + "\n",
                                              encoding="utf-8", newline="\n")
        (BASELINE / "report.md").write_text(report.render_run(run), encoding="utf-8",
                                            newline="\n")
        print(f"Baseline replaced with {path}")
        return 0
    if not (BASELINE / "report.json").exists():
        raise ConfigError("no baseline/report.json: save one with `bench report --save`")
    baseline = json.loads((BASELINE / "report.json").read_text(encoding="utf-8"))
    against = report.render_against(run, baseline)
    out = path.with_name("against-baseline.md")
    out.write_text(against, encoding="utf-8", newline="\n")
    sys.stdout.reconfigure(encoding="utf-8")  # a pipe on Windows is cp1252: no Δ
    print(against + f"\nWritten to {out}")
    return 0


def main(argv: list[str] | None = None) -> int:
    p = argparse.ArgumentParser(prog="bench", description=__doc__)
    sub = p.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list", help="list the tests")
    r = sub.add_parser("run", help="build, run and compare tests")
    r.add_argument("tests", nargs="*", help="test or tier names (default: all)")
    r.add_argument("--opt", action="append",
                   help="optimization level such as Os or O2 (or --opt=-O2), "
                        "repeatable (default: the test's opts, else Os and O2)")
    r.add_argument("--tools", type=Path, default=ROOT / "tools.toml")
    r.add_argument("--report-dir", type=Path)
    r.add_argument("--enforce-thresholds", action="store_true",
                   help="fail tests whose size or cycles are over threshold")
    rp = sub.add_parser("report", help="compare a run with the baseline in baseline/")
    rp.add_argument("run", nargs="?", type=Path,
                    help="a run's report.json (default: the newest in reports/)")
    rp.add_argument("--save", action="store_true",
                    help="make the run the new baseline instead")
    rt = sub.add_parser("runtime", help="check that clang assembles runtime/ the way gas does")
    rt.add_argument("--tools", type=Path, default=ROOT / "tools.toml")
    zb = sub.add_parser("zig-build", help="check the psx Zig package with examples/zig-hello")
    zb.add_argument("--tools", type=Path, default=ROOT / "tools.toml")
    hz = sub.add_parser("hazards", help="look for MIPS I hazards and non-MIPS I instructions")
    hz.add_argument("files", nargs="*", type=Path,
                    help="objects, archives or ELFs (default: both runtime libraries)")
    hz.add_argument("--tools", type=Path, default=ROOT / "tools.toml")
    sub.add_parser("abi-gen", help="regenerate abi/o32-calls from ps1bench/abigen.py")
    iso = sub.add_parser("iso", help="build the hardware test disc and boot it in PCSX-Redux")
    iso.add_argument("tests", nargs="*",
                     help=f"test or tier names (default: {' and '.join(ISO_TESTS)})")
    iso.add_argument("--out", type=Path, default=ROOT / "build" / "iso")
    iso.add_argument("--no-emulator", action="store_true",
                     help="only build the image")
    iso.add_argument("--bios", type=Path,
                     help="BIOS for the emulator check (default: tools.toml's), "
                          "such as a dump of the console's own")
    iso.add_argument("--tools", type=Path, default=ROOT / "tools.toml")
    args = p.parse_args(argv)

    try:
        if args.cmd == "list":
            for t in discover_tests():
                print(t.relative_to(ROOT).as_posix())
            return 0
        if args.cmd == "report":
            return _report(args.run, args.save)
        if args.cmd == "runtime":
            return _runtime(load_tools(args.tools))
        if args.cmd == "hazards":
            return _hazards(load_tools(args.tools), args.files)
        if args.cmd == "abi-gen":
            return abigen.main()
        if args.cmd == "zig-build":
            return _zig_build(load_tools(args.tools))
        if args.cmd == "iso":
            specs = [load_test(t) for t in _select(args.tests or list(ISO_TESTS))]
            return _iso(load_tools(args.tools), specs, args.out, not args.no_emulator,
                        args.bios)

        tools = load_tools(args.tools)
        specs = [load_test(t) for t in _select(args.tests)]
    except ConfigError as e:
        print(f"bench: {e}", file=sys.stderr)
        return 2

    toolchains = [Gcc(tools), GccRt(tools), GccZig(tools), Clang(tools)]
    results = []
    for spec in specs:
        opts = [opt_flag(o) for o in args.opt] if args.opt else spec.opts
        res = run_test(spec, opts, toolchains, tools,
                       args.enforce_thresholds)
        results.append(res)
        print(f"{res.status}  {spec.name}")
        for o in res.opts:
            for prob in o.problems:
                print(f"      {o.opt}: {prob}")
        for s in res.skipped:
            if not s.endswith(NOT_USED):
                print(f"      skipped {s}")

    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S")
    out_dir = args.report_dir or ROOT / "reports" / stamp
    json_path, md_path = report.write(results, out_dir)
    failed = sum(r.status == "FAIL" for r in results)
    print(f"\n{len(results) - failed} passed, {failed} failed. Report: {md_path}")
    return 1 if failed else 0
