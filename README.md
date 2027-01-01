# ps1-toolchain-bench

A differential test and benchmark harness for PlayStation 1 toolchains. It compiles the same C source with nugget's GCC 16.2 and with the [PS1 LLVM fork](https://github.com/MagicalBearClaw/llvm-project-ps1-mips), runs both headless in PCSX-Redux, and compares their output, exit code, size and cycles.

GCC is the baseline. The `clang` variant uses only the fork's tools: clang, its integrated assembler, lld, compiler-rt and `llvm-psxexe`.

A third variant, `gcc-rt`, links GCC's objects with the fork's compiler-rt builtins instead of libgcc, so any difference from `gcc` comes from the runtime library. `gcc-zig` does the same with the Zig fork's `compiler_rt`.

Tests can also have C++ sources (`.cpp`), built as nugget builds psyqo: `-std=c++20 -fno-exceptions -fno-rtti` with nugget's EASTL. clang has no C++ headers for psx, so it uses GCC's libstdc++ headers. Nothing links a C++ runtime, so a test cannot use static constructors, `new` or exceptions.

Tests can also have Zig sources, built with the [PS1 Zig fork](https://github.com/MagicalBearClaw/zig-ps1). Every variant links the same Zig object with its own C objects and runtime library. `-O0`, `-Os` and `-O2` mean `Debug`, `ReleaseSmall` and `ReleaseFast`. `-Osafe` means `ReleaseSafe`, with the C code at `-O2`. Without `[zig]` in `tools.toml` these tests and the `gcc-zig` variant are skipped.

The `clang` and `gcc-rt` variants need `ninja clang lld builtins llvm-objcopy llvm-psxexe` in the LLVM build directory. Without `[clang]` in `tools.toml`, or without the builtins, they are skipped, and `run` says so.

## Setup

1. Install the tools listed in [docs/tools.md](docs/tools.md): GCC 16.2 (`mipsel-none-elf`), PCSX-Redux CLI, and Python 3.11 or newer.
2. Run `git submodule update --init` to fetch nugget, pinned to the commit the PCSX-Redux build uses, CoreMark, pinned at v1.02, and PSn00bSDK, pinned at v0.24.
3. Copy `tools.example.toml` to `tools.toml` and set the paths. `tools.toml` is ignored by git.
4. Optional: for the Psy-Q tests, set `[psyq]` in `tools.toml` to Sony's Psy-Q SDK and `psyq-obj-parser`. Without it, those tests are skipped.
5. Optional: for the hardware disc, set `[mkpsxiso]` in `tools.toml`.

## Usage

```
python -I bench.py list
python -I bench.py run                      # every test, at its own levels
python -I bench.py run micro                # a whole tier
python -I bench.py run micro/hello --opt O2
python -I bench.py run --enforce-thresholds # also fail on size or cycle growth
python -I bench.py report                   # the newest run against baseline/
python -I bench.py report --save            # make the newest run the baseline
python -I bench.py runtime                  # clang vs gas on the runtime's assembly
python -I bench.py zig-build                # the psx Zig package, see "Zig programs"
python -I bench.py hazards [files]          # look for MIPS I hazards in compiled code
python -I bench.py abi-gen                   # regenerate abi/o32-calls, see "ABI"
python -I bench.py iso [tests]              # the hardware disc, see "Hardware disc"
```

- `run` prints PASS or FAIL for each test and exits with 1 if any test failed.
- Each run writes `reports/<time>/report.md` and `report.json`.
- Build outputs, build logs and emulator logs go to `build/<test>/<toolchain>/<opt>/`.

A test **fails** when:
- it does not build;
- it times out;
- its exit code differs from `exit_code`;
- its stdout differs from `expected.txt`;
- another output format it asks for does not do what its ELF does;
- the GCC and clang variants differ in stdout or exit code;
- with `--enforce-thresholds`, clang's text, data or cycles grow past the test's threshold compared with GCC.

## Tests

The six tiers are `micro/`, `suites/` (CoreMark, Dhrystone), `examples/` (nugget, PSn00bSDK), `hazard/`, `zig/` and `abi/`. A test is a directory under a tier with a `test.toml`. Every key in it is optional:

```toml
sources = ["main.c"]   # default: every .c, .cpp, .s and .zig file in the directory
runtime = "nugget"     # nugget crt0 + printf; "none" = the sources define _start
exit_code = 0          # what the program passes to pcsx_exit()
timeout = 60           # seconds of emulator wall time
toolchains = ["gcc", "gcc-rt", "gcc-zig", "clang"]  # which variants to build
opts = ["O0", "Osafe", "Os", "O2"]       # levels to build at (default: Os and O2)
formats = ["ps-exe", "cpe", "bin"]       # also check these formats (default: none)
include = ["port"]     # header and .incbin directories, relative to the test directory
cflags = ["-std=gnu89"]                  # for the test's own C files, after the harness's
stdout_ignore = ["^Total ticks"]         # regexes for output lines that may differ
frames = 120           # stop a demo that never exits at this vsync and check its picture
frame_call = "GPD_PlayFrame"             # with frames: count calls of this function instead
hazard_allow = ["hz_old_*"]              # functions whose hazards are on purpose
cross = ["callee.c"]   # C sources built by the other compiler, see "ABI"
psyq = ["gpu", "etc"]  # Psy-Q libraries to link, see "Psy-Q libraries"

[thresholds]           # growth allowed against GCC, in percent (default 5)
text = 5
data = 5
cycles = 5
```

[micro/README.md](micro/README.md) lists the micro tests, including one benchmark per M5 optimization ticket. [suites/README.md](suites/README.md) describes the CoreMark and Dhrystone ports. [examples/README.md](examples/README.md) lists the nugget and PSn00bSDK examples and how each is checked.

`stdout_ignore` is for a benchmark's own timing or a compiler's name: matching lines are left out of every stdout check, between compilers and against `expected.txt`, and out of the report. `emulator.log` keeps them.

`frames` is for a demo that never exits. The Lua probe counts vsyncs from when the program is loaded, captures the displayed picture at the `frames`-th one and quits with exit code 70, so `exit_code` cannot be set. GCC and clang must display the same picture, compared as its size, depth and CRC-32. Cycles cover a fixed time, so they are not compared or reported. Each variant's picture is left in `build/` as `frame.raw` and `frame.raw.png`. A demo that does a fixed amount of work per vsync wait can fall a frame behind when its code is slower, so its picture at a given vsync depends on speed. For such a demo, `frame_call` counts calls of a function instead: the picture is taken when it is called for the `frames + 1`-th time. Exec breakpoints need PCSX-Redux's debugger, which only slows the interpreter down.

An `expected.txt` next to it holds the exact expected stdout. C tests include `bench.h`, which provides nugget's `ramsyscall_printf` and `bench_exit(code)`.

The `zig/` tests run in all four Zig modes. They can import `include/bench.zig` as `bench`: BIOS calls, `print`, `exit`, a panic handler, and `hide`, which hides a value from the optimizer.

`zig/hello` prints through BIOS `putchar` and `std.fmt`.

`zig/smoke` runs integer, float, struct, slice and `align(1)` operations on the PS1 and compares each result with the compiler's own compile-time result.

`zig/div-zero` checks `@divTrunc` by zero: `break 7` without safety checks, a panic with them.

`zig/c-abi` checks the o32 calling convention between Zig and C in both directions: scalars, 64-bit values, soft floats, structs and unions of many sizes, returned aggregates and variadic calls. Its `types.h` and `abi.zig` hold the same list of types.

`zig/atomics` checks `std.atomic.Value` and the atomic builtins, including against an interrupt handler.

`zig/gte` runs psyqo's GTE kernels ported to Zig, with the inputs and `expected.txt` of `examples/psyqo-gte`. It needs a Zig fork built against the LLVM fork from 2026-12-20 on, which has `ctc2` and `cfc2`.

### Output formats

Every test runs its ELF. `formats` adds others, for each variant and `-O` level:

| Format | Made with | Check |
|---|---|---|
| `ps-exe` | `ps-exe.ld`, then `llvm-psxexe` (clang) or `objcopy` (GCC) | Runs in PCSX-Redux; same stdout and exit code as the ELF |
| `cpe` | `cpe.ld`, then `objcopy -O binary` | The same |
| `bin` | `ps-exe.ld`, then `objcopy -O binary` without the EXE header | Same bytes as the PS-X EXE after its header. PCSX-Redux cannot load it: a `.bin` does not say where it goes |

`micro/hello` checks all three.

## Zig programs

This repository is also a Zig package, `psx`, that lets `zig build` make PS1 programs. It needs the [PS1 Zig fork](https://github.com/MagicalBearClaw/zig-ps1), and the [PS1 LLVM fork](https://github.com/MagicalBearClaw/llvm-project-ps1-mips)'s `llvm-psxexe` and `llvm-objcopy`. [examples/zig-hello](examples/zig-hello) is a complete project:

```
cd examples/zig-hello
zig build -Dllvm-bin=G:/git/llvm-project-ps1-mips/build/bin                # zig-out/bin/hello.ps-exe
zig build -Dllvm-bin=... -Doutput=cpe -Doptimize=small                     # or elf, exe, bin
zig build run -Dllvm-bin=... -Dpcsx-redux=<pcsx-redux.exe> -Dbios=<file>   # arguments after -- go to PCSX-Redux
```

The tools are also found in `PATH`; then `-Dllvm-bin` and `-Dpcsx-redux` are not needed.

- The program starts in nugget's crt0, which calls `export fn main`. It is linked with nugget's `ps-exe.ld` (`cpe.ld` for a CPE).
- There is no SDK in the package: the example calls the BIOS itself.
- To use it elsewhere, run `zig fetch --save git+https://github.com/MagicalBearClaw/ps1-toolchain-bench` and `@import("psx")` in `build.zig`.

`python -I bench.py zig-build` builds the example in every format and optimize mode and runs it in PCSX-Redux.

## Hazards

The emulator does not show every MIPS I pipeline hazard. `bench hazards` reads GNU objdump's listing instead and reports:

- an instruction that reads a register right after it was loaded, or read from a coprocessor;
- a write to HI or LO within two instructions after `mfhi` or `mflo`;
- instructions that MIPS I does not have.

It follows branches. Without arguments it checks LLVM's psx compiler-rt and Zig's `compiler_rt`. Give it an object, archive or ELF to check that. It does not know the GTE's hazards.

`bench run` runs the same check on every build that is ours, so a hazard fails the variant even when the emulator's output happens to be right. It checks the whole ELF of the clang, gcc-rt and gcc-zig variants, and the Zig objects and clang-built `cross` objects of the gcc variant. The rest of a gcc build is not checked: gas pads GCC's code, and nugget's hand-written code is not ours to judge. A test whose hand-written code breaks a rule on purpose names those functions in `hazard_allow`, as whole names with `*` and `?` wildcards.

## Hardware disc

`bench iso` builds a CD image for a real PS1 (a modchipped one: the image has no licence data) and boots it in PCSX-Redux first:

```
python -I bench.py iso                  # zig/hello, the hazard tier and the GTE suite
python -I bench.py iso hazard/hilo      # any tests
python -I bench.py iso --no-emulator    # only the image
```

The image is `build/iso/image/ps1bench.bin` and `.cue`. It boots a launcher (`iso/`), which runs every variant of the tests one after another, compares each output and exit code with what `bench run` expects, and shows the results on the TV. The test programs are the bench's own builds, compiled with `BENCH_DISC` so that `bench_exit` returns to the launcher. A canary with a wrong expected output shows that mismatches are reported, and a second page (X on the pad) shows readings for hazards only the console can answer.

`bench iso` passes when, in PCSX-Redux, every variant passes and the canary is reported. It refuses a test whose program would reach the launcher's memory (0x801C0000) or that prints with a printf conversion the launcher lacks. The run on the console is manual: see [docs/hardware-runs.md](docs/hardware-runs.md).

## ABI

`abi/o32-calls` checks that objects from GCC and from clang call each other correctly, as Psy-Q libraries need. `ps1bench/abigen.py` generates it, in the style of GCC's struct-layout-1, and `python -I bench.py abi-gen` rewrites it. The output is checked in, and a self-test fails when it is stale.

`callee.c` is the test's `cross` source: the gcc variant builds it with clang and links with GNU ld and libgcc, the clang variant builds it with GCC and links with lld and compiler-rt. `main.c` calls each `fN` in `callee.c`, which checks its arguments, calls `gN` in `main.c` with them and checks the result. Each program so tests both directions of a call, and the two variants swap compilers and linkers. Struct arguments are copied, so the callee overwrites its copies and the caller checks that its own objects did not change.

It covers:
- scalars, `long long`, soft `float`, `double` and `long double`, `_Bool`, pointers and enums, as arguments and return values;
- structs and unions by value: small, large, odd-sized, packed, over-aligned, with bitfields, nested, split between registers and stack;
- struct returns, which o32 always passes through memory: GCC's default is the same as nugget's `-fno-reg-struct-return`;
- varargs, including structs and doubles, and a `va_list` passed to the other compiler's code;
- layout: `sizeof`, `_Alignof` and `offsetof` of every type and a hash of the bytes of each bitfield struct, as each compiler sees them.

Each failure prints the function and argument, such as `FAIL g12 arg 3`, or the layout entry.

## Psy-Q libraries

Sony's Psy-Q libraries link into GCC and clang programs alike. The SDK is Sony's, so it is not in this repository: `[psyq]` in `tools.toml` names the SDK directory (the one with `lib/` and `include/`) and pcsx-redux's `psyq-obj-parser`. [docs/tools.md](docs/tools.md) says where they came from.

A test lists the libraries it needs in `psyq`, by short name: `"etc"` is `LIBETC.LIB`. The first build that needs them converts the whole SDK into `build/psyq/`, as [nugget's psyq/README.md](third_party/nugget/psyq/README.md) describes, and later builds reuse it:

1. Each `.LIB` is split into its Psy-Q objects (`ps1bench/psyq.py`).
2. `psyq-obj-parser <object> -n -o <object>.o` converts each object to ELF.
3. `mipsel-none-elf-ar rcs lib<name>.a` archives them again.
4. The headers are copied with lowercase names, as nugget's code includes them.

The libraries link in a group (`--start-group`), after the test's objects and nugget's crt0 and before the runtime library: GNU ld in the gcc variant, lld in the clang variant. The include path gets the SDK's headers and nugget's `psyq/include` (its GTE macros without DMPSX).

Two tests use them. Both pass with GCC and clang:
- `examples/psyq-libs` calls LIBC2, LIBGTE, LIBETC and LIBGPU and prints the results. Each call is a REL26 relocation and each table access a HI16/LO16 pair. `sprintf`'s format `switch` is a table of REL32 words, and so is LIBETC's interrupt dispatch, which its vsync callback goes through.
- `examples/nugget-psyq-cube` is nugget's `cube` example, unmodified: LIBGTE and LIBGPU draw a cube and the debug font. GCC and clang must draw the same picture.

Limits:
- **crt0 objects** (`2MBYTE.OBJ`, `8MBYTE.OBJ`, `NOHEAP.OBJ`, `NONE3.OBJ`) are not converted: they need their own linker script. nugget's crt0 replaces them. In the libraries, only LIBSN's `SNMAIN` (also a crt0) and `CACHE` fail to convert. Both are left out of `libsn.a` and listed in `build/psyq/skipped.txt`.
- **`lui`/`ori` pairs** cannot be relocated: `psyq-obj-parser` only converts HI16 with an add (`addiu`, or a load or store offset), as Sony's libraries use. Sony's compiler made no `ori` pairs in them.
- **`.comm` symbols** become `.bss` symbols, `psyq-obj-parser`'s default. Its `-c` option keeps them as ELF COMMON instead, which Psy-Q code with shared tentative definitions and `-fcommon` would need. The harness does not use it.
- **Headers** declare functions K&R style, as `f()`. C23, GCC 15's default, reads that as taking no arguments, so tests that include them set `cflags = ["-std=gnu17"]`. The headers also need a set include order, as `cube.c` notes.
- **Module names** in a `.LIB` are cut to 8 characters, so LIBGTE has 30 modules whose name another one shares, such as three `SMP_00_1`. Each gets its own file here (`smp_00_1-2.o`). nugget's converted `psyq-4.7-converted` archive has only one of each: its `libgte.a` has 509 members, not 539, and lacks `LightColor` and `OuterProduct0`.

## What is measured

- **Build.** The GCC variant uses nugget's `common.mk` flags, plus `-msoft-float` and `-lgcc`. Without `-msoft-float`, GCC emits FPU instructions for float code, and the R3000A has no FPU. It links the crt0, `printf` and `ps-exe.ld` in [runtime/](runtime/README.md), which are nugget's files copied unchanged with their MIT licence. The clang variant assembles and links the same files. It uses the matching flags that the psx triple does not already imply.
- **Size.** Sizes come from the ELF:
  - text is the executable sections;
  - data is the other loaded sections;
  - bss is the NOBITS sections.

  The 2048-byte PS-X EXE header and nugget's `PADD` padding at the end of `.data` are not counted.
- **Code.** For each variant, GNU objdump lists the test's own C and C++ functions as they were linked, each cut to its symbol's size. The runtime libraries, assembly and Zig sources are not counted. The report gives, for GCC and clang:
  - instructions and NOPs;
  - filled delay slots: the share of branch and jump delay slots that hold something other than a NOP;
  - load NOPs: NOPs right after a load, `mfc0`, `mfc2` or `cfc2`;
  - HI/LO NOPs: NOPs within two instructions after `mfhi` or `mflo`;
  - frames: functions that move the stack pointer.

  A NOP in a delay slot counts only as an empty slot.
- **Runtime libraries.** For tests that build `gcc-rt` or `gcc-zig`, the report compares their cycles with the `gcc` variant: the same GCC objects with compiler-rt or Zig's `compiler_rt` instead of libgcc.
- **Cycles.** PCSX-Redux runs with the interpreter, which gives the same count on every run. Counting starts when the BIOS reaches the shell and stops when the program calls `pcsx_exit()` (see `ps1bench/lua/cycles.lua`).

## Baseline

[docs/gte-baseline.md](docs/gte-baseline.md) records the GTE kernels' cycles against GCC (MIC-45), the reference for M5's GTE work.

`baseline/` holds a committed run at `-Os` and `-O2`: the newest run with every test passing, re-saved as changes merge. Each M5 change is measured against it:

```
python -I bench.py run --opt Os --opt O2
python -I bench.py report
```

`report` prints every test and level of the run, and writes it to `against-baseline.md` next to the run: clang's size and cycles against GCC, the code metrics, and how clang's text, cycles and NOPs changed since the baseline. A test the baseline does not have says `new`. When a change is merged, or tests are added, `report --save` replaces the baseline with the newest run; commit `baseline/` with it.

## Self-tests

```
python -I -m unittest discover -s selftest -t .
```

Work is tracked in the Linear project "PS1 MIPS Toolchain (LLVM + Zig)".
