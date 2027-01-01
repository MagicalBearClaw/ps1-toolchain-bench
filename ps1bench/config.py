"""Tool locations (tools.toml) and test definitions (test.toml)."""

import re
import tomllib
from dataclasses import dataclass, field
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TIERS = ("micro", "suites", "examples", "hazard", "zig", "abi")
TOOLCHAINS = ("gcc", "gcc-rt", "gcc-zig", "clang")
# Output formats a test can ask for besides the ELF every test runs.
FORMATS = ("ps-exe", "cpe", "bin")
PSX_TRIPLE = "mipsel-sony-psx"
DEFAULT_THRESHOLD_PCT = 5.0
DEFAULT_OPTS = ("-Os", "-O2")
# The exit code the Lua probe quits with once it has captured the frame a
# `frames` test asks for.
FRAMES_EXIT_CODE = 70


class ConfigError(Exception):
    pass


@dataclass
class Tools:
    gcc_prefix: str
    pcsx_exe: Path
    bios: Path
    clang_bin: Path | None
    zig_exe: Path | None = None
    # Sony's Psy-Q SDK (the directory with lib/ and include/) and
    # pcsx-redux's psyq-obj-parser, for tests with psyq libraries.
    psyq_sdk: Path | None = None
    psyq_parser: Path | None = None
    # mkpsxiso, for bench iso (the hardware disc).
    mkpsxiso: Path | None = None
    # Sony's licence sectors for the disc (Psy-Q's cdgen/LCNSFILE), if any.
    mkpsxiso_license: Path | None = None

    @property
    def zig_lib(self) -> Path:
        """The Zig fork's lib directory: <checkout>/build/stage3/bin/zig.exe uses <checkout>/lib."""
        return self.zig_exe.parents[3] / "lib"

    @property
    def clang_builtins(self) -> Path | None:
        """The fork's compiler-rt builtins for psx (`ninja builtins`), if built."""
        if self.clang_bin is None:
            return None
        found = sorted((self.clang_bin.parent / "lib" / "clang").glob(
            f"*/lib/{PSX_TRIPLE}/libclang_rt.builtins.a"))
        return found[-1] if found else None


def opt_flag(name: str) -> str:
    """Accept a level as O2 or -O2."""
    return name if name.startswith("-") else "-" + name


@dataclass
class TestSpec:
    name: str
    dir: Path
    sources: list[Path]
    runtime: str
    exit_code: int
    timeout: float
    thresholds: dict[str, float]
    toolchains: tuple[str, ...] = TOOLCHAINS
    formats: tuple[str, ...] = ()
    opts: tuple[str, ...] = DEFAULT_OPTS
    include: tuple[Path, ...] = ()
    cflags: tuple[str, ...] = ()
    expected_stdout: str | None = field(default=None, repr=False)
    stdout_ignore: tuple[re.Pattern, ...] = ()
    frames: int | None = None
    frame_call: str | None = None
    hazard_allow: tuple[str, ...] = ()
    cross: tuple[Path, ...] = ()
    psyq: tuple[str, ...] = ()

    def comparable(self, stdout: str | None) -> str | None:
        """stdout without the lines stdout_ignore matches: what the checks compare."""
        if stdout is None or not self.stdout_ignore:
            return stdout
        return "".join(line for line in stdout.splitlines(keepends=True)
                       if not any(p.search(line) for p in self.stdout_ignore))


def load_tools(path: Path) -> Tools:
    if not path.is_file():
        raise ConfigError(f"{path} not found: copy tools.example.toml to tools.toml "
                          "and set the paths for this machine")
    with path.open("rb") as f:
        t = tomllib.load(f)
    try:
        clang = t.get("clang", {})
        zig = t.get("zig", {})
        psyq = t.get("psyq", {})
        mkpsxiso = t.get("mkpsxiso", {})
        return Tools(
            gcc_prefix=t["gcc"]["prefix"],
            pcsx_exe=Path(t["pcsx-redux"]["exe"]),
            bios=Path(t["pcsx-redux"]["bios"]),
            clang_bin=Path(clang["bin"]) if clang.get("bin") else None,
            zig_exe=Path(zig["exe"]) if zig.get("exe") else None,
            psyq_sdk=Path(psyq["sdk"]) if psyq.get("sdk") else None,
            psyq_parser=Path(psyq["parser"]) if psyq.get("parser") else None,
            mkpsxiso=Path(mkpsxiso["exe"]) if mkpsxiso.get("exe") else None,
            mkpsxiso_license=Path(mkpsxiso["license"]) if mkpsxiso.get("license") else None,
        )
    except KeyError as e:
        raise ConfigError(f"{path}: missing key {e}") from None


def load_test(test_dir: Path) -> TestSpec:
    """Read <tier>/<name>/test.toml. Every key is optional.

    sources   files to build, relative to the test directory
              (default: every .c, .s and .zig file in it). The Zig fork
              builds each .zig file to an object, whatever the toolchain
    runtime   "nugget" links nugget's crt0 and printf; "none" links only the
              sources, which must define _start (default "nugget")
    exit_code value the program passes to pcsx_exit() (default 0)
    frames    stop the program at this many vsyncs after it is loaded and
              capture the displayed picture, for a demo that never exits.
              The emulator then exits with FRAMES_EXIT_CODE, so exit_code
              cannot be set. GCC and clang must display the same picture;
              cycles are not compared (default: run until the program exits)
    frame_call  count calls of this function instead of vsyncs: the picture
              is captured when it is called for the (frames + 1)-th time,
              after `frames` calls. For a demo that does a fixed amount of
              work per vsync wait, whose picture at a given vsync depends on
              how fast the code is (default: count vsyncs)
    timeout   seconds of emulator wall time (default 60)
    toolchains  the toolchains to build with, from "gcc", "gcc-rt",
              "gcc-zig" and "clang" (default all)
    formats   output formats to check besides the ELF, from "ps-exe", "cpe"
              and "bin" (default none)
    opts      levels to build at, such as "O0" or "Os". "Osafe" is -O2 for C
              and ReleaseSafe for Zig (default "Os" and "O2")
    include   directories to search for headers and .incbin files, relative
              to the test directory, for C and assembly (default none)
    cflags    options for the test's own C sources, after the harness's, for
              both compilers (default none)
    stdout_ignore  regular expressions for output lines that may differ from
              run to run or compiler to compiler, such as a benchmark's own
              timing. Matching lines are left out of every stdout check and of
              the report; emulator.log keeps them (default none)
    hazard_allow  functions whose MIPS I hazards are on purpose, such as the
              hand-written asm of a hazard test. Whole names, with fnmatch
              wildcards (default none). Every other function of a clang,
              gcc-rt or gcc-zig build, and the Zig code of a gcc build, must
              pass the hazard checker
    cross     C sources, from sources, built by the other C compiler: clang
              in the gcc, gcc-rt and gcc-zig variants, GCC in the clang
              variant. Each variant still links with its own linker and
              runtime library. For tests of calls between GCC and clang
              objects (default none)
    psyq      Psy-Q libraries to link, by short name: "etc" for LIBETC.LIB.
              The harness converts the SDK that tools.toml names, adds its
              headers and links the libraries in a group, after the test's
              objects and before the runtime library. The test is skipped
              without an SDK (default none)
    [thresholds]  text / data / cycles growth allowed against GCC, in
              percent (default 5 each)

    An expected.txt file next to test.toml, if present, is the exact stdout.
    """
    spec_file = test_dir / "test.toml"
    with spec_file.open("rb") as f:
        t = tomllib.load(f)

    if "sources" in t:
        sources = [test_dir / s for s in t["sources"]]
    else:
        sources = sorted(p for p in test_dir.iterdir() if p.suffix in (".c", ".cpp", ".s", ".zig"))
    if not sources:
        raise ConfigError(f"{spec_file}: no sources")

    runtime = t.get("runtime", "nugget")
    if runtime not in ("nugget", "none"):
        raise ConfigError(f"{spec_file}: runtime must be \"nugget\" or \"none\"")

    thresholds = {k: DEFAULT_THRESHOLD_PCT for k in ("text", "data", "cycles")}
    for k, v in t.get("thresholds", {}).items():
        if k not in thresholds:
            raise ConfigError(f"{spec_file}: unknown threshold {k!r}")
        thresholds[k] = float(v)

    toolchains = tuple(t.get("toolchains", TOOLCHAINS))
    if not toolchains or any(tc not in TOOLCHAINS for tc in toolchains):
        raise ConfigError(f"{spec_file}: toolchains must be a non-empty list from {TOOLCHAINS}")

    formats = tuple(t.get("formats", ()))
    if any(f not in FORMATS for f in formats):
        raise ConfigError(f"{spec_file}: formats must be a list from {FORMATS}")

    opts = tuple(opt_flag(o) for o in t.get("opts", DEFAULT_OPTS))
    if not opts:
        raise ConfigError(f"{spec_file}: opts must not be empty")

    for key in ("include", "cflags", "hazard_allow", "cross", "psyq"):
        value = t.get(key, [])
        if not isinstance(value, list) or not all(isinstance(v, str) for v in value):
            raise ConfigError(f"{spec_file}: {key} must be a list of strings")
    include = tuple(test_dir / d for d in t.get("include", []))
    cross = tuple(test_dir / s for s in t.get("cross", []))
    for src in cross:
        if src.suffix != ".c" or src not in sources:
            raise ConfigError(f"{spec_file}: cross: {src.name} is not one of the test's C sources")

    psyq = tuple(t.get("psyq", []))
    for lib in psyq:
        if not re.fullmatch(r"[a-z0-9_]+", lib):
            raise ConfigError(f"{spec_file}: psyq: {lib!r} is not a library's short name, "
                              "such as \"etc\" for LIBETC.LIB")

    ignore = t.get("stdout_ignore", [])
    if not isinstance(ignore, list) or not all(isinstance(v, str) for v in ignore):
        raise ConfigError(f"{spec_file}: stdout_ignore must be a list of strings")
    try:
        ignore = tuple(re.compile(p) for p in ignore)
    except re.error as e:
        raise ConfigError(f"{spec_file}: stdout_ignore: {e}") from None

    frames = t.get("frames")
    if frames is not None:
        if type(frames) is not int or frames <= 0:
            raise ConfigError(f"{spec_file}: frames must be a positive integer")
        if "exit_code" in t:
            raise ConfigError(f"{spec_file}: frames and exit_code cannot both be set: "
                              f"the harness stops the program with {FRAMES_EXIT_CODE}")
    frame_call = t.get("frame_call")
    if frame_call is not None:
        if frames is None:
            raise ConfigError(f"{spec_file}: frame_call needs frames")
        if not isinstance(frame_call, str) or not frame_call:
            raise ConfigError(f"{spec_file}: frame_call must be a function name")

    expected = test_dir / "expected.txt"
    spec = TestSpec(
        name=test_dir.relative_to(ROOT).as_posix(),
        dir=test_dir,
        sources=sources,
        runtime=runtime,
        exit_code=FRAMES_EXIT_CODE if frames else int(t.get("exit_code", 0)),
        timeout=float(t.get("timeout", 60)),
        thresholds=thresholds,
        toolchains=toolchains,
        formats=formats,
        opts=opts,
        include=include,
        cflags=tuple(t.get("cflags", [])),
        stdout_ignore=ignore,
        frames=frames,
        frame_call=frame_call,
        hazard_allow=tuple(t.get("hazard_allow", [])),
        cross=cross,
        psyq=psyq,
    )
    if expected.is_file():
        spec.expected_stdout = spec.comparable(
            expected.read_text(encoding="utf-8").replace("\r\n", "\n"))
    return spec


def discover_tests() -> list[Path]:
    """Every directory under a tier that has a test.toml."""
    found = []
    for tier in TIERS:
        found += sorted(p.parent for p in (ROOT / tier).rglob("test.toml"))
    return found
