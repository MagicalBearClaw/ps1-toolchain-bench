"""Checks on one build variant, and GCC-versus-clang comparison of two."""

import math
from dataclasses import dataclass, field

METRICS = ("text", "data", "cycles")


@dataclass
class FormatRun:
    """One output format besides the ELF. ran is False for a format the
    emulator cannot load, which is only checked against another file."""
    format: str
    ran: bool
    stdout: str | None = None
    exit_code: int | None = None
    error: str | None = None
    frame: str | None = None


@dataclass
class Variant:
    toolchain: str
    opt: str
    built: bool
    stdout: str | None = None
    exit_code: int | None = None
    cycles: int | None = None
    sizes: dict[str, int] = field(default_factory=dict)
    error: str | None = None
    formats: list[FormatRun] = field(default_factory=list)
    code: dict[str, int] = field(default_factory=dict)  # CodeStats of the test's C code
    frame: str | None = None  # the picture a `frames` test displayed, from describe_frame
    hazards: list[str] = field(default_factory=list)  # from hazards.check_file

    def metric(self, name: str) -> int | None:
        return self.cycles if name == "cycles" else self.sizes.get(name)


@dataclass
class Comparison:
    deltas: dict[str, float]
    over_threshold: list[str]
    problems: list[str]


def delta_pct(base: int, cand: int) -> float:
    """Relative change of cand against base, in percent."""
    if base == 0:
        return 0.0 if cand == 0 else math.inf
    return (cand - base) * 100.0 / base


def check_variant(v: Variant, expected_exit: int, expected_stdout: str | None,
                  expect_frame: bool = False) -> list[str]:
    """Problems with one variant on its own: build, run, exit code, expected
    output, the captured frame of a `frames` test, and hazards in its code."""
    if v.error:
        return [v.error]
    problems = [f"hazard: {h}" for h in v.hazards]
    if expect_frame and v.frame is None:
        problems.append("no frame captured")
    if v.exit_code != expected_exit:
        problems.append(f"exit code {v.exit_code}, expected {expected_exit}")
    if expected_stdout is not None and v.stdout != expected_stdout:
        problems.append("stdout differs from expected.txt")
    return problems


def check_formats(v: Variant) -> list[str]:
    """Problems with the variant's other output formats: each must do what its ELF does."""
    problems = []
    for f in v.formats:
        if f.error:
            problems.append(f"{f.format}: {f.error}")
        elif f.ran:
            if f.exit_code != v.exit_code:
                problems.append(f"{f.format}: exit code {f.exit_code}, the ELF gives {v.exit_code}")
            if f.stdout != v.stdout:
                problems.append(f"{f.format}: stdout differs from the ELF's")
            if f.frame != v.frame:
                problems.append(f"{f.format}: displayed frame differs from the ELF's")
    return problems


def compare_pair(base: Variant, cand: Variant, thresholds: dict[str, float]) -> Comparison:
    """Compare a candidate (clang) against the baseline (GCC) at one -O level.

    Behaviour must match exactly. Size and cycle growth past a threshold is
    reported in over_threshold; getting smaller or faster never is.
    """
    problems = []
    if base.stdout != cand.stdout:
        problems.append(f"stdout differs between {base.toolchain} and {cand.toolchain}")
    if base.exit_code != cand.exit_code:
        problems.append(f"exit code differs between {base.toolchain} ({base.exit_code}) "
                        f"and {cand.toolchain} ({cand.exit_code})")
    if base.frame != cand.frame:
        problems.append(f"displayed frame differs between {base.toolchain} and {cand.toolchain}")

    deltas, over = {}, []
    for name in METRICS:
        b, c = base.metric(name), cand.metric(name)
        if b is None or c is None:
            continue
        deltas[name] = delta_pct(b, c)
        if deltas[name] > thresholds[name]:
            over.append(name)
    return Comparison(deltas=deltas, over_threshold=over, problems=problems)
