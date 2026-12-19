"""Check the psx Zig package (build.zig) by building and running examples/zig-hello.

Every output format is built in every optimize mode. The ELF, PS-X EXE and CPE
must boot and print the expected text. PCSX-Redux cannot load a .bin, so that
one must be the EXE without its header. Last, `zig build run` itself is run.
"""

import subprocess
from collections.abc import Iterator
from pathlib import Path

from . import emulator
from .build import check_bin, zig_env
from .config import ROOT, Tools

EXAMPLE = ROOT / "examples" / "zig-hello"
MODES = ("debug", "safe", "small", "fast")
# -Doutput value to file name. exe comes before bin, which is compared with it.
OUTPUTS = {"elf": "hello.elf", "exe": "hello.ps-exe", "cpe": "hello.cpe", "bin": "hello.bin"}
EXPECTED = "".join(f"Hello from Zig, {i}\n" for i in (1, 2, 3))
TIMEOUT = 60


def _zig(tools: Tools, args: list[str], log: Path) -> subprocess.CompletedProcess:
    proc = subprocess.run([str(tools.zig_exe), "build", f"-Dllvm-bin={tools.clang_bin}", *args],
                          cwd=EXAMPLE, env=zig_env(), capture_output=True, text=True,
                          errors="replace", stdin=subprocess.DEVNULL, timeout=600)
    log.write_text(" ".join(proc.args) + "\n" + proc.stdout + proc.stderr, encoding="utf-8")
    return proc


def _check_output(tools: Tools, mode: str, output: str, out: Path) -> str | None:
    log = out / f"{output}.log"
    if _zig(tools, [f"-Doutput={output}", f"-Doptimize={mode}", "--prefix", str(out)], log).returncode:
        return f"zig build failed (see {log})"
    image = out / "bin" / OUTPUTS[output]
    if output == "bin":
        return check_bin(image, out / "bin" / OUTPUTS["exe"])
    result = emulator.run(tools.pcsx_exe, tools.bios, image, TIMEOUT)
    if result.error:
        return result.error
    if result.exit_code != 0 or result.stdout != EXPECTED:
        return f"exit code {result.exit_code}, printed {result.stdout!r}"
    return None


def check(tools: Tools, out: Path) -> Iterator[tuple[str, str | None]]:
    """Yield each check's name and what is wrong, or None."""
    for mode in MODES:
        (out / mode).mkdir(parents=True, exist_ok=True)
        for output in OUTPUTS:
            yield f"{output} {mode}", _check_output(tools, mode, output, out / mode)

    log = out / "run.log"
    proc = _zig(tools, ["run", f"-Dpcsx-redux={tools.pcsx_exe}", f"-Dbios={tools.bios}",
                        "--", "-cli", "-no-ui", "-testmode"], log)
    printed = emulator.parse_output(proc.stdout + proc.stderr).stdout
    ok = proc.returncode == 0 and EXPECTED in printed
    yield "zig build run", None if ok else f"exit code {proc.returncode} (see {log})"
