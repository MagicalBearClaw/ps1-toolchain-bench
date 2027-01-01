"""Build a test with one toolchain at one -O level."""

import os
import subprocess
from dataclasses import dataclass, field
from pathlib import Path

from . import psyq
from .config import ROOT, TestSpec, Tools
from .runtime import (CLANG_TARGET, CPE_LDSCRIPTS, CRT0, GCC_ARCHFLAGS as ARCHFLAGS, LDSCRIPTS,
                      PRINTF, RUNTIME)

NUGGET = ROOT / "third_party" / "nugget"
INCLUDE = ROOT / "include"

# From nugget's common.mk (CPPFLAGS), so the GCC variant is built the way
# nugget projects are.
GCC_CFLAGS = ["-ffunction-sections", "-fdata-sections", "-mno-gpopt", "-fomit-frame-pointer",
              "-fno-builtin", "-fno-strict-aliasing", "-Wno-attributes",
              # common.mk probes for this. GCC 16 needs it: without it, volatile
              # loads are folded into the next operation and a 32-bit hardware
              # register read can be narrowed to lhu/lbu.
              "-fno-fuse-ops-with-volatile-access", "-g",
              # Not in common.mk, which leaves GCC's hard-float default: float
              # code would use COP1, which the R3000A does not have, and stop
              # with a Coprocessor Unusable exception. The psx triple is
              # soft-float too. It also selects libgcc's soft-float multilib.
              "-msoft-float"]
# The same options for clang. The psx triple's defaults cover the rest:
# MIPS I, o32, static, no abicalls, soft-float, -G0 and no frame pointer.
# clang never fuses volatile loads, so it needs no option for that.
CLANG_CFLAGS = ["-ffunction-sections", "-fdata-sections", "-fno-builtin", "-fno-strict-aliasing",
                "-Wno-attributes", "-g"]
# C++ sources, after the C options: nugget's psyqo.mk and common.mk
# (CXXFLAGS and psyqo's include directories).
CXXFLAGS = ["-std=c++20", "-fno-exceptions", "-fno-rtti"]
CXX_INCLUDE = [f"-I{NUGGET / 'third_party' / 'EASTL' / 'include'}",
               f"-I{NUGGET / 'third_party' / 'EABase' / 'include' / 'Common'}"]
# clang has no C++ headers for psx, so it uses GCC's libstdc++ (libstdcxx_dirs).
# EASTL's type traits use builtins clang calls deprecated.
CLANG_CXXFLAGS = ["-nostdinc++", "-Wno-deprecated-builtins"]
# Zig's equivalents of the harness's -O levels. The psx target's defaults cover
# the rest. -fstrip: the debug information is not used.
ZIG_TARGET = ["-target", "mipsel-psx"]
ZIG_FLAGS = ["-ffunction-sections", "-fdata-sections", "-fstrip"]
ZIG_MODES = {"-O0": "Debug", "-Osafe": "ReleaseSafe", "-Os": "ReleaseSmall", "-O2": "ReleaseFast"}
NUGGET_RUNTIME = [CRT0, PRINTF]
PSYQ_BUILD = ROOT / "build" / "psyq"
# nugget's GTE macros for the Psy-Q headers, without DMPSX.
PSYQ_NUGGET_INCLUDE = NUGGET / "psyq" / "include"
EXE_HEADER_SIZE = 2048
EXE_HEADER_SECTION = ".PSX_EXE_Header"


class BuildError(Exception):
    def __init__(self, message: str, log: str):
        super().__init__(message)
        self.log = log


class Unavailable(Exception):
    """The toolchain cannot build this variant yet; the variant is skipped."""


def libstdcxx_dirs(gcc_prefix: str) -> list[Path]:
    """GCC's libstdc++ header directories, as g++ searches them: <target>/include/c++/<ver>
    next to GCC's bin directory, and its <target> subdirectory. The prefix names the
    target: <bin>/mipsel-none-elf-."""
    prefix = Path(gcc_prefix)
    target = prefix.name.rstrip("-")
    versions = sorted((prefix.parent.parent / target / "include" / "c++").glob("*"))
    if not versions:
        raise Unavailable(f"no libstdc++ headers for {target} next to {prefix.parent}")
    base = versions[-1]
    return [base, base / target]


def _run(cmd: list[str], log: list[str], env: dict[str, str] | None = None) -> None:
    log.append(" ".join(cmd))
    proc = subprocess.run(cmd, capture_output=True, text=True, errors="replace",
                          stdin=subprocess.DEVNULL, env=env)
    if proc.stdout or proc.stderr:
        log.append(proc.stdout + proc.stderr)
    if proc.returncode != 0:
        raise BuildError(f"{Path(cmd[0]).name} exited with {proc.returncode}", "\n".join(log))


@dataclass
class Build:
    """A linked test. images maps each other output format to its file.
    c_objects are the objects of the test's own C sources, zig_objects those
    of its Zig sources. clang_objects are those clang built in a GCC variant:
    its cross sources."""
    elf: Path
    images: dict[str, Path] = field(default_factory=dict)
    c_objects: list[Path] = field(default_factory=list)
    zig_objects: list[Path] = field(default_factory=list)
    clang_objects: list[Path] = field(default_factory=list)


def check_bin(binary: Path, exe: Path) -> str | None:
    """A .bin is the image the PS-X EXE loads, without the EXE header.

    PCSX-Redux cannot load a .bin: nothing in it says where it goes.
    """
    image = exe.read_bytes()[EXE_HEADER_SIZE:]
    if not image or binary.read_bytes() != image:
        return f"{binary.name} is not {exe.name} without its header"
    return None


def c_opt(opt: str) -> str:
    """The C compilers' option for a level: only Zig has a safe mode."""
    return "-O2" if opt == "-Osafe" else opt


DISC_C_DEFINE = "-DBENCH_DISC"
DISC_ASM_DEFINE = "-Wa,--defsym,BENCH_DISC=1"


def zig_cmd(tools: Tools, src: Path, obj: Path, opt: str, disc: bool = False) -> list[str]:
    """Compile a .zig file with the Zig fork. It can import include/bench.zig as "bench".

    bench.zig imports "bench_options"; a disc build (MIC-40) gets the options
    that make bench.exit return to the disc's launcher."""
    if tools.zig_exe is None:
        raise Unavailable("no [zig] exe in tools.toml")
    if opt not in ZIG_MODES:
        raise Unavailable(f"Zig has no equivalent of {opt}")
    # These options are per module and have to come before its -M.
    flags = [*ZIG_TARGET, "-O", ZIG_MODES[opt], *ZIG_FLAGS]
    options = "bench_options_disc.zig" if disc else "bench_options.zig"
    return [str(tools.zig_exe), "build-obj", f"-femit-bin={obj}",
            *flags, "--dep", "bench", f"-Mroot={src}",
            *flags, "--dep", "bench_options", f"-Mbench={INCLUDE / 'bench.zig'}",
            *flags, f"-Mbench_options={INCLUDE / options}"]


def build_zig_runtime(tools: Tools, opt: str, out: Path, log: list[str]) -> Path:
    """Build Zig's compiler_rt, which Zig otherwise links into each program itself."""
    if tools.zig_exe is None:
        raise Unavailable("no [zig] exe in tools.toml")
    if opt not in ZIG_MODES:
        raise Unavailable(f"Zig has no equivalent of {opt}")
    out.mkdir(parents=True, exist_ok=True)
    lib = out / "libcompiler_rt.a"
    _run([str(tools.zig_exe), "build-lib", *ZIG_TARGET, "-O", ZIG_MODES[opt], *ZIG_FLAGS,
          "-fno-compiler-rt", "--name", "compiler_rt", f"-femit-bin={lib}",
          str(tools.zig_lib / "compiler_rt.zig")], log, zig_env())
    return lib


def psyq_dir(tools: Tools) -> Path:
    """The converted Psy-Q SDK, converting it the first time."""
    if tools.psyq_sdk is None:
        raise Unavailable("no [psyq] sdk in tools.toml")
    if tools.psyq_parser is None:
        raise Unavailable("no [psyq] parser (psyq-obj-parser) in tools.toml")
    try:
        return psyq.convert(tools.psyq_sdk, tools.psyq_parser, tools.gcc_prefix + "ar", PSYQ_BUILD)
    except (OSError, psyq.PsyqError) as e:
        raise BuildError(f"cannot convert the Psy-Q SDK: {e}", str(e)) from None


def psyq_link_args(lib_dir: Path, names: tuple[str, ...]) -> list[str]:
    """Both drivers' options for Psy-Q libraries. They call each other in
    every direction, so they go in one group, as in nugget's cube example."""
    return [f"-L{lib_dir}", "-Wl,--start-group", *(f"-l{n}" for n in names), "-Wl,--end-group"]


def zig_env() -> dict[str, str]:
    """Keep Zig's caches in build/."""
    cache = str(ROOT / "build" / "zig-cache")
    return {**os.environ, "ZIG_GLOBAL_CACHE_DIR": cache, "ZIG_LOCAL_CACHE_DIR": cache}


class Toolchain:
    """Compile, link and convert a test. Subclasses supply the commands.

    They build the C and assembly sources. Zig sources are always built by the
    Zig fork, so they are linked with each toolchain's objects in turn.
    """
    name: str

    def __init__(self, tools: Tools):
        self.tools = tools

    def check_available(self) -> None:
        """Raise Unavailable if the toolchain is missing something."""

    def cross_compiler(self) -> "Toolchain":
        """The other C compiler, which builds a test's cross sources."""
        raise NotImplementedError

    def prepare_runtime(self, opt: str, out: Path, log: list[str]) -> None:
        """Build the runtime library, for a toolchain that has no ready one."""

    def compile_cmd(self, src: Path, obj: Path, opt: str, include: tuple[Path, ...] = (),
                    cflags: tuple[str, ...] = (), defines: tuple[str, ...] = ()) -> list[str]:
        """The test's own options: include directories for C and assembly,
        cflags for C only. defines go to C or assembly as they are."""
        raise NotImplementedError

    def link_cmd(self, objs: list[str], elf: Path, scripts: list[Path], opt: str,
                 libs: list[str] = ()) -> list[str]:
        """libs: libraries to link after objs, before the runtime library."""
        raise NotImplementedError

    def exe_cmd(self, elf: Path, exe: Path) -> list[str]:
        """Convert a ps-exe.ld link to a PS-X EXE."""
        return [*self.objcopy(), "-O", "binary", str(elf), str(exe)]

    def objcopy(self) -> list[str]:
        raise NotImplementedError

    def build(self, spec: TestSpec, opt: str, out: Path, disc: bool = False) -> Build:
        """disc: build for the hardware disc (MIC-40). Every source, the
        runtime's too, gets BENCH_DISC, which only changes bench_exit."""
        self.check_available()
        cross = self.cross_compiler() if spec.cross else None
        if cross:
            cross.check_available()
        out.mkdir(parents=True, exist_ok=True)
        include, libs = spec.include, []
        if spec.psyq:
            converted = psyq_dir(self.tools)
            include = (*include, converted / "include", PSYQ_NUGGET_INCLUDE)
            missing = [n for n in spec.psyq if not (converted / "lib" / f"lib{n}.a").is_file()]
            if missing:
                raise BuildError(f"no Psy-Q library {', '.join(missing)}",
                                 f"not in {converted / 'lib'}: {missing}")
            libs = psyq_link_args(converted / "lib", spec.psyq)
        sources = list(spec.sources)
        if spec.runtime == "nugget":
            sources = NUGGET_RUNTIME + sources

        log, objs, c_objects, zig_objects, clang_objects = [], [], [], [], []
        for i, src in enumerate(sources):
            obj = out / f"{i:02d}-{src.stem}.o"
            if src.suffix == ".zig":
                _run(zig_cmd(self.tools, src, obj, opt, disc), log, zig_env())
                zig_objects.append(obj)
            else:
                own = src in spec.sources
                cc = cross if src in spec.cross else self
                defines = ()
                if disc:
                    defines = (DISC_ASM_DEFINE,) if src.suffix == ".s" else (DISC_C_DEFINE,)
                _run(cc.compile_cmd(src, obj, c_opt(opt), include if own else (),
                                    spec.cflags if own else (), defines), log)
                if cc.name == "clang" and self.name != "clang":
                    clang_objects.append(obj)
            if src.suffix in (".c", ".cpp") and src in spec.sources:
                c_objects.append(obj)
            objs.append(str(obj))

        self.prepare_runtime(opt, out, log)
        elf, exe = out / "test.elf", out / "test.ps-exe"
        _run(self.link_cmd(objs, elf, LDSCRIPTS, c_opt(opt), libs), log)
        _run(self.exe_cmd(elf, exe), log)
        built = Build(elf, c_objects=c_objects, zig_objects=zig_objects,
                      clang_objects=clang_objects)
        if "ps-exe" in spec.formats:
            built.images["ps-exe"] = exe
        if "cpe" in spec.formats:
            # cpe.ld puts the CPE header in the image, as ps-exe.ld does.
            cpe_elf, cpe = out / "test-cpe.elf", out / "test.cpe"
            _run(self.link_cmd(objs, cpe_elf, CPE_LDSCRIPTS, c_opt(opt), libs), log)
            _run([*self.objcopy(), "-O", "binary", str(cpe_elf), str(cpe)], log)
            built.images["cpe"] = cpe
        if "bin" in spec.formats:
            binary = out / "test.bin"
            _run([*self.objcopy(), "-O", "binary", "-R", EXE_HEADER_SECTION, str(elf),
                  str(binary)], log)
            built.images["bin"] = binary
        (out / "build.log").write_text("\n".join(log), encoding="utf-8")
        return built


class Gcc(Toolchain):
    """nugget's GCC with its libgcc."""
    name = "gcc"

    def __init__(self, tools: Tools):
        super().__init__(tools)
        self.prefix = tools.gcc_prefix

    def cross_compiler(self) -> Toolchain:
        return Clang(self.tools)

    def runtime_libs(self) -> list[str]:
        # nugget's common.mk links with -nostdlib and no -lgcc; the GCC
        # driver would add libgcc, and soft-float and 64-bit code need it.
        return ["-lgcc"]

    def objcopy(self) -> list[str]:
        return [self.prefix + "objcopy"]

    def compile_cmd(self, src: Path, obj: Path, opt: str, include: tuple[Path, ...] = (),
                    cflags: tuple[str, ...] = (), defines: tuple[str, ...] = ()) -> list[str]:
        own_inc = [f"-I{d}" for d in include]
        cc = self.prefix + "gcc"
        if src.suffix == ".s":
            # -msoft-float marks the object soft-float like the C code, so
            # the linker does not warn about mixing float ABIs.
            return [cc, *ARCHFLAGS, "-msoft-float", f"-I{RUNTIME}", f"-I{NUGGET}", *own_inc, "-g",
                    *defines, "-c", "-o", str(obj), str(src)]
        cxx = []
        if src.suffix == ".cpp":
            cc, cxx = self.prefix + "g++", [*CXXFLAGS, *CXX_INCLUDE]
        return [cc, *ARCHFLAGS, *GCC_CFLAGS, *cxx, opt, f"-I{NUGGET}", f"-I{INCLUDE}", *own_inc,
                *cflags, *defines, "-c", "-o", str(obj), str(src)]

    def link_cmd(self, objs: list[str], elf: Path, scripts: list[Path], opt: str,
                 libs: list[str] = ()) -> list[str]:
        return [self.prefix + "gcc", "-g", "-o", str(elf), *objs, *libs,
                f"-Wl,-Map={elf.with_suffix('.map')}", "-nostdlib",
                *(f"-T{s}" for s in scripts), "-static", "-Wl,--gc-sections", *ARCHFLAGS,
                "-Wl,--oformat=elf32-littlemips", opt, "-fno-fuse-ops-with-volatile-access",
                "-msoft-float", *self.runtime_libs()]


def _need_builtins(tools: Tools) -> None:
    if tools.clang_builtins is None:
        raise Unavailable("no compiler-rt builtins for psx (build `ninja builtins` "
                          "in the clang build directory)")


class GccRt(Gcc):
    """GCC's code linked with the fork's compiler-rt builtins instead of libgcc.

    The same objects as the gcc variant, so a difference in output comes from
    the runtime library alone. libgcc is not linked: anything compiler-rt is
    missing fails the link.
    """
    name = "gcc-rt"

    def check_available(self) -> None:
        _need_builtins(self.tools)

    def runtime_libs(self) -> list[str]:
        return [str(self.tools.clang_builtins)]


class GccZig(Gcc):
    """GCC's code linked with the Zig fork's compiler_rt instead of libgcc.

    Like gcc-rt, it checks a runtime library alone.
    """
    name = "gcc-zig"

    def prepare_runtime(self, opt: str, out: Path, log: list[str]) -> None:
        self.lib = build_zig_runtime(self.tools, opt, out, log)

    def runtime_libs(self) -> list[str]:
        return [str(self.lib)]


class Clang(Toolchain):
    """The PS1 LLVM fork: clang, its integrated assembler, lld and compiler-rt.

    It builds the same crt0 and links with the same scripts as GCC.
    """
    name = "clang"

    def check_available(self) -> None:
        if self.tools.clang_bin is None:
            raise Unavailable("no [clang] bin in tools.toml")
        _need_builtins(self.tools)

    def cross_compiler(self) -> Toolchain:
        return Gcc(self.tools)

    def _tool(self, name: str) -> str:
        return str(self.tools.clang_bin / name)

    def objcopy(self) -> list[str]:
        return [self._tool("llvm-objcopy")]

    def compile_cmd(self, src: Path, obj: Path, opt: str, include: tuple[Path, ...] = (),
                    cflags: tuple[str, ...] = (), defines: tuple[str, ...] = ()) -> list[str]:
        own_inc = [f"-I{d}" for d in include]
        cc = [self._tool("clang"), *CLANG_TARGET]
        if src.suffix == ".s":
            return [*cc, f"-I{RUNTIME}", f"-I{NUGGET}", *own_inc, "-g", *defines, "-c", "-o",
                    str(obj), str(src)]
        cxx = []
        if src.suffix == ".cpp":
            cc = [self._tool("clang++"), *CLANG_TARGET]
            stdlib = [a for d in libstdcxx_dirs(self.tools.gcc_prefix) for a in ("-isystem", str(d))]
            cxx = [*CXXFLAGS, *CLANG_CXXFLAGS, *stdlib, *CXX_INCLUDE]
        return [*cc, *CLANG_CFLAGS, *cxx, opt, f"-I{NUGGET}", f"-I{INCLUDE}", *own_inc, *cflags,
                *defines, "-c", "-o", str(obj), str(src)]

    def link_cmd(self, objs: list[str], elf: Path, scripts: list[Path], opt: str,
                 libs: list[str] = ()) -> list[str]:
        # The driver picks ld.lld and adds the compiler-rt builtins after libs.
        return [self._tool("clang"), *CLANG_TARGET, "-o", str(elf), *objs, *libs,
                f"-Wl,-Map={elf.with_suffix('.map')}", *(f"-T{s}" for s in scripts),
                "-Wl,--gc-sections", "-Wl,--oformat=elf32-littlemips"]

    def exe_cmd(self, elf: Path, exe: Path) -> list[str]:
        return [self._tool("llvm-psxexe"), str(elf), "-o", str(exe)]
