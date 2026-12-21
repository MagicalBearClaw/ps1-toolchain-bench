"""JSON and markdown reports of a run, and a run against the baseline."""

import json
import math
from dataclasses import asdict, dataclass, field
from pathlib import Path

from .codestats import CodeStats
from .compare import Comparison, Variant, delta_pct


@dataclass
class OptResult:
    opt: str
    variants: list[Variant]
    comparison: Comparison | None
    problems: list[str]


@dataclass
class TestResult:
    name: str
    status: str  # PASS, FAIL
    opts: list[OptResult]
    skipped: list[str] = field(default_factory=list)


def _json_safe(obj):
    if isinstance(obj, float) and math.isinf(obj):
        return "inf"
    if isinstance(obj, dict):
        return {k: _json_safe(v) for k, v in obj.items()}
    if isinstance(obj, list):
        return [_json_safe(v) for v in obj]
    return obj


def _fmt_delta(d) -> str:
    if d is None:
        return "–"
    if d == "inf" or math.isinf(d):
        return "+inf%"
    return f"{d:+.1f}%"


def _fmt_int(n: int | None) -> str:
    return "–" if n is None else f"{n:,}"


def _variant(o: dict, toolchain: str) -> dict | None:
    return next((v for v in o["variants"] if v["toolchain"] == toolchain), None)


def _stats(v: dict | None) -> CodeStats | None:
    return CodeStats(**v["code"]) if v and v.get("code") else None


def _pair(gcc, clang, show) -> str:
    """'GCC / clang' for one metric; – where a side has no value."""
    def one(s):
        value = show(s) if s else None
        return "–" if value is None else value
    return f"{one(gcc)} / {one(clang)}"


def _fill(s: CodeStats) -> str | None:
    return None if s.fill_rate is None else f"{s.fill_rate:.0f}%"


def _code_cells(o: dict) -> list[str]:
    gcc, clang = _stats(_variant(o, "gcc")), _stats(_variant(o, "clang"))
    return [_pair(gcc, clang, lambda s: f"{s.instructions:,}"),
            _pair(gcc, clang, lambda s: f"{s.nops:,}"),
            _pair(gcc, clang, _fill),
            _pair(gcc, clang, lambda s: f"{s.load_nops:,}"),
            _pair(gcc, clang, lambda s: f"{s.hilo_nops:,}"),
            _pair(gcc, clang, lambda s: f"{s.frames:,}" if s.functions else None)]


CODE_HEADER = ["Instructions", "NOPs", "Filled slots", "Load NOPs", "HI/LO NOPs", "Frames"]
CODE_NOTE = ("Code columns are GCC / clang, counted in the test's own C functions as "
             "linked: filled slots are delay slots that hold something other than a NOP, "
             "and frames are functions that move the stack pointer.")


def _row(cells: list[str]) -> str:
    return "| " + " | ".join(cells) + " |"


def render_run(results: list[dict]) -> str:
    """The markdown report of one run, from its JSON form."""
    lines = ["# ps1bench report", "",
             "Deltas are clang against GCC; positive means bigger or slower.", "",
             _row(["Test", "Opt", "Status", "GCC text", "GCC data", "GCC cycles",
                   "Δ text", "Δ data", "Δ cycles", "Notes"]),
             "|---|---|---|---:|---:|---:|---:|---:|---:|---|"]
    for r in results:
        for o in r["opts"]:
            gcc = _variant(o, "gcc")
            c = o["comparison"]
            d = c["deltas"] if c else {}
            notes = list(o["problems"])
            if c and c["over_threshold"]:
                notes.append("over threshold: " + ", ".join(c["over_threshold"]))
            notes += [f"skipped: {s}" for s in r["skipped"]]
            lines.append(_row([
                r["name"], o["opt"], "FAIL" if o["problems"] else "PASS",
                _fmt_int(gcc["sizes"].get("text") if gcc else None),
                _fmt_int(gcc["sizes"].get("data") if gcc else None),
                _fmt_int(gcc["cycles"] if gcc else None),
                _fmt_delta(d.get("text")), _fmt_delta(d.get("data")),
                _fmt_delta(d.get("cycles")), "; ".join(notes)]))
    lines += ["", "## Code", "", CODE_NOTE, "",
              _row(["Test", "Opt", *CODE_HEADER]), "|---|---|" + "---:|" * len(CODE_HEADER)]
    for r in results:
        for o in r["opts"]:
            lines.append(_row([r["name"], o["opt"], *_code_cells(o)]))
    lines += ["", "## Runtime libraries", "",
              "Cycles of GCC's code linked with each runtime library, against libgcc "
              "(the gcc variant). Only tests that build gcc-rt or gcc-zig are listed.", "",
              _row(["Test", "Opt", "libgcc cycles", "Δ compiler-rt", "Δ Zig compiler_rt"]),
              "|---|---|---:|---:|---:|"]
    for r in results:
        for o in r["opts"]:
            gcc = _variant(o, "gcc")
            others = [_variant(o, t) for t in ("gcc-rt", "gcc-zig")]
            if not gcc or not any(others):
                continue
            lines.append(_row([r["name"], o["opt"], _fmt_int(gcc["cycles"]),
                               *(_cycles_delta(gcc, v) for v in others)]))
    return "\n".join(lines) + "\n"


def _cycles_delta(base: dict, v: dict | None) -> str:
    if not v or base["cycles"] is None or v["cycles"] is None:
        return "–"
    return _fmt_delta(delta_pct(base["cycles"], v["cycles"]))


def to_json(results: list[TestResult]) -> list[dict]:
    return _json_safe([asdict(r) for r in results])


def write(results: list[TestResult], out_dir: Path) -> tuple[Path, Path]:
    out_dir.mkdir(parents=True, exist_ok=True)
    json_path, md_path = out_dir / "report.json", out_dir / "report.md"
    data = to_json(results)
    # LF on every system: the baseline is a copy of a run, and it is committed.
    json_path.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8", newline="\n")
    md_path.write_text(render_run(data), encoding="utf-8", newline="\n")
    return json_path, md_path


def _change(old: int | None, new: int | None) -> str:
    """How a clang metric moved since the baseline."""
    if old is None or new is None:
        return "–"
    if old == new:
        return "="
    return f"{new - old:+,} ({_fmt_delta(delta_pct(old, new))})"


def render_against(run: list[dict], baseline: list[dict]) -> str:
    """A run's clang results against GCC and against the baseline's clang results.

    Rows are the run's tests and levels; one the baseline does not have says
    "new". The baseline columns show what changed in the fork since then.
    """
    base = {(r["name"], o["opt"]): o for r in baseline for o in r["opts"]}
    lines = ["# ps1bench against the baseline", "",
             "Δ columns are clang against GCC in this run. The baseline columns are "
             "clang in this run against clang in the baseline; negative is better.",
             "", CODE_NOTE, "",
             _row(["Test", "Opt", "Δ text", "Δ cycles", *CODE_HEADER,
                   "Text since baseline", "Cycles since baseline", "NOPs since baseline"]),
             "|---|---|---:|---:|" + "---:|" * (len(CODE_HEADER) + 3)]
    for r in run:
        for o in r["opts"]:
            c = o["comparison"]
            d = c["deltas"] if c else {}
            clang = _variant(o, "clang")
            old = base.get((r["name"], o["opt"]))
            if old is None:
                since = ["new"] * 3
            else:
                old_clang = _variant(old, "clang")
                now_s, old_s = _stats(clang), _stats(old_clang)
                since = [_change(old_clang and old_clang["sizes"].get("text"),
                                 clang and clang["sizes"].get("text")),
                         _change(old_clang and old_clang["cycles"], clang and clang["cycles"]),
                         _change(old_s and old_s.nops, now_s and now_s.nops)]
            lines.append(_row([r["name"], o["opt"], _fmt_delta(d.get("text")),
                               _fmt_delta(d.get("cycles")), *_code_cells(o), *since]))
    return "\n".join(lines) + "\n"
