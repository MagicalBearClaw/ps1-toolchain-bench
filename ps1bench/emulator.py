"""Run a PS1 executable headless in PCSX-Redux and collect what it did."""

import re
import struct
import subprocess
import zlib
from dataclasses import dataclass
from pathlib import Path

LUA_PROBE = Path(__file__).with_name("lua") / "cycles.lua"
LOADED_PREFIX = "Successful: new PC"
BENCH_PREFIX = "BENCH_"
QUIT_MARK = "BENCH_CYCLES="
# What the emulator logs when the probe's frame_call breakpoint fires.
BREAKPOINT_PREFIX = "Breakpoint triggered: "
# What the debugger's call stack tracker logs, with the PC, when the program
# stores to a stack slot it cannot place, such as a large frame's saves.
CALLSTACK_LOG = re.compile(r"[0-9a-f]{8}: \[CS\] ")
# PCSX.GPU.takeScreenShot()'s depth enum.
FRAME_BPP = {0: 16, 1: 24}

Frame = tuple[int, int, int]  # width, height, bits per pixel


@dataclass
class Output:
    loaded: bool
    stdout: str
    cycles: int | None
    frame: Frame | None = None


@dataclass
class RunResult:
    exit_code: int | None
    stdout: str
    cycles: int | None
    error: str | None
    raw: str
    frame: str | None = None  # describe_frame of the captured picture


def parse_output(raw: str) -> Output:
    """Split PCSX-Redux's stdout into the program's own output and the cycle count.

    The program's output is every line after the loader's "Successful: new PC"
    line, up to the quit marker, without the Lua probe's own lines and the
    emulator's breakpoint and call stack logs. Trailing
    whitespace is stripped from each line (the BIOS TTY ends lines with CRLF).
    Cycles run from the shell being reached (the BIOS is booted and the
    executable is about to be loaded) to the emulator quitting.
    """
    lines = [line.rstrip() for line in raw.splitlines()]
    marks = {}
    for line in lines:
        if line.startswith(BENCH_PREFIX) and "=" in line:
            key, _, value = line.partition("=")
            marks.setdefault(key, int(value))

    program, loaded, in_program = [], False, False
    for line in lines:
        if not loaded and line.startswith(LOADED_PREFIX):
            loaded = in_program = True
            continue
        if in_program:
            if line.startswith(QUIT_MARK):
                in_program = False
            elif not (line.startswith((BENCH_PREFIX, BREAKPOINT_PREFIX))
                      or CALLSTACK_LOG.match(line)):
                program.append(line)

    cycles = None
    if "BENCH_SHELL" in marks and "BENCH_CYCLES" in marks:
        cycles = marks["BENCH_CYCLES"] - marks["BENCH_SHELL"]
    frame = None
    if all(f"BENCH_FRAME_{k}" in marks for k in "WH") and \
            marks.get("BENCH_FRAME_BPP") in FRAME_BPP:
        frame = (marks["BENCH_FRAME_W"], marks["BENCH_FRAME_H"],
                 FRAME_BPP[marks["BENCH_FRAME_BPP"]])
    stdout = "".join(line + "\n" for line in program)
    return Output(loaded=loaded, stdout=stdout, cycles=cycles, frame=frame)


def describe_frame(pixels: bytes, frame: Frame) -> str:
    """What a `frames` test compares: the picture's size, depth and CRC-32."""
    w, h, bpp = frame
    return f"{w}x{h} {bpp}bpp crc32 {zlib.crc32(pixels):08x}"


def _expand5(v: int) -> int:
    return (v << 3) | (v >> 2)


def frame_png(pixels: bytes, frame: Frame) -> bytes:
    """The captured picture as an 8-bit RGB PNG, for a person to look at.

    16-bit pixels are the GPU's 15-bit colour, red in the low bits; 24-bit
    pixels are R, G, B bytes.
    """
    w, h, bpp = frame
    rows = []
    for y in range(h):
        if bpp == 24:
            row = pixels[y * w * 3:(y + 1) * w * 3]
        else:
            line = struct.unpack_from(f"<{w}H", pixels, y * w * 2)
            row = bytes(c for p in line for c in (_expand5(p & 31), _expand5(p >> 5 & 31),
                                                   _expand5(p >> 10 & 31)))
        rows.append(b"\0" + row)

    def chunk(kind: bytes, body: bytes) -> bytes:
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))


def _lua_string(text: str) -> str:
    return '"' + text.replace("\\", "\\\\").replace('"', '\\"') + '"'


def run_iso(exe: Path, bios: Path, cue: Path, timeout: float) -> RunResult:
    """Boot the BIOS from a disc image, as the console would, and run until
    something calls pcsx_exit(). stdout is everything the emulator printed."""
    cmd = [str(exe), "-cli", "-stdout", "-testmode", "-no-ui", "-interpreter", "-run",
           "-bios", str(bios), "-iso", str(cue)]
    try:
        proc = subprocess.run(cmd, capture_output=True, timeout=timeout,
                              stdin=subprocess.DEVNULL)
    except subprocess.TimeoutExpired as e:
        raw = (e.stdout or b"").decode("utf-8", "replace")
        return RunResult(None, raw, None, f"timed out after {timeout:g} s", raw)
    raw = proc.stdout.decode("utf-8", "replace") + proc.stderr.decode("utf-8", "replace")
    return RunResult(proc.returncode, raw, None, None, raw)


def run(exe: Path, bios: Path, program: Path, timeout: float, frames: int | None = None,
        frame_file: Path | None = None, frames_exit: int = 0,
        frame_address: int | None = None) -> RunResult:
    """Boot the BIOS, load the program and run it until it calls pcsx_exit().

    The interpreter is used, not the dynarec: its cycle counts are
    deterministic and closer to the hardware.

    With frames, the probe stops the program at that many vsyncs after it is
    loaded and the emulator exits with frames_exit. The displayed picture is
    left in frame_file as raw pixels and in frame_file.png. With frame_address
    as well, the probe counts calls of the function there instead of vsyncs;
    that needs the debugger, which only makes the interpreter slower.
    """
    cmd = [str(exe), "-cli", "-stdout", "-testmode", "-no-ui", "-interpreter", "-run",
           "-bios", str(bios), "-loadexe", str(program), "-dofile", str(LUA_PROBE)]
    if frames:
        frame_file.unlink(missing_ok=True)
        args = [str(frames), _lua_string(frame_file.resolve().as_posix()), str(frames_exit)]
        if frame_address is not None:
            args.append(f"0x{frame_address:08x}")
            cmd.append("-debugger")
        cmd += ["-exec", f"ps1bench_frames({', '.join(args)})"]
    try:
        proc = subprocess.run(cmd, capture_output=True, timeout=timeout,
                              stdin=subprocess.DEVNULL)
    except subprocess.TimeoutExpired as e:
        raw = (e.stdout or b"").decode("utf-8", "replace")
        out = parse_output(raw)
        return RunResult(None, out.stdout, None, f"timed out after {timeout:g} s", raw)

    raw = proc.stdout.decode("utf-8", "replace") + proc.stderr.decode("utf-8", "replace")
    out = parse_output(raw)
    error = None if out.loaded else "the emulator did not load the program"
    frame = None
    if frames and out.frame and frame_file.is_file():
        pixels = frame_file.read_bytes()
        w, h, bpp = out.frame
        if len(pixels) == w * h * bpp // 8:
            frame = describe_frame(pixels, out.frame)
            frame_file.with_suffix(frame_file.suffix + ".png").write_bytes(
                frame_png(pixels, out.frame))
        else:
            error = error or f"{frame_file.name} has {len(pixels)} bytes, not {w}x{h}x{bpp // 8}"
    return RunResult(proc.returncode, out.stdout, out.cycles, error, raw, frame)
