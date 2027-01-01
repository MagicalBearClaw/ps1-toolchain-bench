# MIC-45 GTE Test Suite Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Check psyqo's GTE kernels built with GCC, clang and Zig in PCSX-Redux, put them on the hardware disc, and record clang vs GCC cycles as the M5 baseline.

**Architecture:** The harness learns `.cpp` sources (g++ / clang++ with nugget's psyqo flags; clang borrows GCC's libstdc++ headers). A new `examples/psyqo-gte` test uses psyqo's headers unmodified; `zig/gte` ports the same kernels. Both print values a host-side GTE model predicts.

**Tech Stack:** Python 3.11 harness (`ps1bench/`, unittest self-tests), C++20, Zig (PS1 fork), PCSX-Redux.

**Spec:** `docs/superpowers/specs/2027-01-01-mic-45-gte-suite-design.md`

## Global Constraints

- No LLVM changes; a clang slowdown is recorded, not fixed.
- psyqo headers are used unmodified (`third_party/nugget/psyqo/gte-kernels.hh`, `gte-registers.hh`).
- C++ flags: `-std=c++20 -fno-exceptions -fno-rtti`, `-I<nugget>/third_party/EASTL/include`, `-I<nugget>/third_party/EABase/include/Common`. clang adds `-nostdinc++ -isystem <gcc>/mipsel-none-elf/include/c++/<ver> -isystem <same>/mipsel-none-elf -Wno-deprecated-builtins`.
- Tests must not need a C++ runtime (no static constructors, no `new`).
- Self-tests: `python -I -m unittest discover -s selftest -t .` stays green.
- Commits end with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Python files written with `\n` line endings.
- Never write to %TEMP%; scratch goes to the session scratchpad.

## Review Focus

1. A `.cpp` file in a test that lists no `sources` — expected: picked up like `.c`.
2. clang++ finding GCC's libstdc++ when the GCC version directory changes — expected: found by glob, clear `BuildError`/`Unavailable` if absent.
3. Code metrics on C++ functions (mangled names) — expected: counted, not dropped.
4. `bench iso` printf check skipping `.cpp` sources — expected: `.cpp` checked too.
5. GTE write→command spacing in the C++ test — expected: every write before a command or read uses psyqo's `Safe` form, so GCC builds are correct without assembler padding.

---

### Task 1: C++ sources in the harness

**Files:**
- Modify: `ps1bench/config.py` (default source discovery), `ps1bench/build.py` (`Gcc.compile_cmd`, `Clang.compile_cmd`, c_objects), `ps1bench/disc.py` (printf check sources)
- Test: `selftest/test_build.py`, `selftest/test_config.py`, `selftest/test_disc.py`
- Docs: `README.md` (test.toml `sources` comment, "What is measured" Code bullet)

**Interfaces:**
- Produces: `CXXFLAGS: list[str]` in `build.py`; `libstdcxx_dirs(gcc_prefix: str) -> list[Path]` in `build.py` raising `Unavailable` when no `include/c++/<ver>` exists; `.cpp` objects in `Build.c_objects`.

- [ ] **Step 1: Write failing tests** in `CompileCmdTest`:
  - `test_cpp_uses_gxx_and_psyqo_flags`: `Gcc.compile_cmd("t.cpp")[0]` ends with `g++`; contains `-std=c++20`, `-fno-exceptions`, `-fno-rtti`, the EASTL and EABase `-I`; test cflags still after `-O2`.
  - `test_clang_cpp_uses_gcc_libstdcxx`: with a temp GCC tree `<tmp>/bin/mipsel-none-elf-` and `<tmp>/mipsel-none-elf/include/c++/16.2.0/mipsel-none-elf`, `Clang.compile_cmd("t.cpp")[0]` ends with `clang++`; contains `-nostdinc++`, `-isystem` followed by both dirs, `-Wno-deprecated-builtins`.
  - `test_c_gets_no_cxx_flags`: `t.c` commands contain none of `-std=c++20`, `-nostdinc++`.
  - `test_libstdcxx_missing_is_unavailable`: empty temp tree raises `Unavailable`.
  - config: `test_default_sources_include_cpp` — a test dir with `main.cpp` and `a.c` lists both.
  - disc: `make_disc`'s printf check sees `.cpp` (factor the source list into `printf_sources(specs) -> list[Path]` and test that).
- [ ] **Step 2: Run** `python -I -m unittest selftest.test_build selftest.test_config selftest.test_disc` — Expected: the new tests FAIL (no `.cpp` handling), the rest pass.
- [ ] **Step 3: Implement.** `.cpp` in `config.py` suffix tuple; `CXXFLAGS` and `libstdcxx_dirs` in `build.py`; compile_cmd branches on `.cpp` (g++ from `self.prefix`, `clang++` via `_tool`); `build()` adds `.cpp` own sources to `c_objects`; `printf_sources` in `disc.py` includes `.cpp`. Link commands are unchanged (no libstdc++).
- [ ] **Step 4: Run** the full self-tests — Expected: all pass.
- [ ] **Step 5: Smoke** — a scratch test dir (in the scratchpad, not committed) with a `main.cpp` printing via `ramsyscall_printf` and `bench_exit(0)` from `bench.h` (wrap includes in `extern "C"` if `bench.h` lacks guards; if so, add `#ifdef __cplusplus` guards to `include/bench.h` as part of this task). Build it through `bench.py run` by pointing a temporary tier or use `examples/psyqo-gte` from Task 2 instead if a scratch tier isn't supported. Expected: gcc and clang PASS.
- [ ] **Step 6: Commit** `harness: build .cpp sources with g++ and clang++ (MIC-45)`.

### Task 2: `examples/psyqo-gte`

**Files:**
- Create: `examples/psyqo-gte/main.cpp`, `host_model.c`, `expected.txt`, `test.toml`
- Modify: `examples/README.md` (table row, as for `psn00b-gte`)

**Interfaces:**
- Consumes: Task 1's `.cpp` support.
- Produces: `expected.txt` lines Task 3's Zig port reproduces exactly; the input constants (documented at the top of `main.cpp` and copied into `host_model.c` and Task 3).

- [ ] **Step 1: Write `host_model.c`** — native GTE model from psx-spx for: MVMVA (sf=1, any of RT×V0/IR with TR/zero), RTPS/RTPT (reuse psn00b-gte's `divide` and UNR table, OFX/OFY/H, SZ FIFO, SXY FIFO), NCLIP (MAC0 = SX0·SY1 + SX1·SY2 + SX2·SY0 − SX0·SY2 − SX1·SY0 − SX2·SY1), AVSZ3/AVSZ4 (MAC0 = ZSF·ΣSZ, OTZ = MAC0>>12 saturated 0..FFFFh), and FLAG bits for every saturation the inputs reach. Inputs: a rotation matrix with non-trivial entries, TR, three vertices, one input set where a projected coordinate saturates SX/SY (FLAG bit 14/13) and one where IR saturates. It prints each kernel's result registers and FLAG as hex, one line per register, prefixed by the kernel name. Build per its header comment; write its output to `expected.txt`.
- [ ] **Step 2: Write `test.toml`** — `toolchains = ["gcc", "clang"]`, `opts = ["Os", "O2"]`, comment naming the model as the source of `expected.txt`. Sources default (main.cpp only; `host_model.c` must be excluded — list `sources = ["main.cpp"]`).
- [ ] **Step 3: Run** `python -I bench.py run examples/psyqo-gte` with `main.cpp` holding only `bench_exit(0)` — Expected: FAIL on stdout mismatch (proves the check bites).
- [ ] **Step 4: Write `main.cpp`** — same inputs via `psyqo::GTE::write<Register, Unsafe>` for all but the last write before a command or read, `Safe` for that one; kernels `Kernels::rt()`, `rtv0tr()`, `rtps()`, `rtpt()`, `nclip()`, `avsz3()`, `avsz4()`; reads via `readRaw<Register, Safe>`. The batch runs 256 times; results of the last pass are printed with `ramsyscall_printf` in the model's format.
- [ ] **Step 5: Run** `python -I bench.py run examples/psyqo-gte` — Expected: PASS for gcc and clang at Os and O2 (4 variants), no hazard failures.
- [ ] **Step 6: Commit** `examples: psyqo-gte runs psyqo's GTE kernels (MIC-45)`.

### Task 3: `zig/gte`

**Files:**
- Create: `zig/gte/main.zig`, `expected.txt` (copy of Task 2's), `test.toml`
- Modify: `README.md` (zig test list)

- [ ] **Step 1: Write `test.toml`** (`toolchains = ["gcc-zig"]`, all four opts) and `expected.txt`; `main.zig` exits 0 only. **Run** `python -I bench.py run zig/gte` — Expected: FAIL on stdout.
- [ ] **Step 2: Write `main.zig`** — register writes/reads as `mtc2`/`ctc2`/`mfc2`/`cfc2` inline asm with two `nop`s after the last write before a command and one after a read (psyqo's Safe spacing), commands as `cop2 0x…` words identical to psyqo's (rtps 0x0180001, rtpt 0x0280030, nclip 0x1400006, avsz3 0x158002d, avsz4 0x168002e, rt = mvmva 0x0480012, rtv0tr = mvmva 0x0480012 with cv=TR as psyqo computes it — take each word from `gte-kernels.hh`), same inputs, 256 passes, printing via `bench.print`.
- [ ] **Step 3: Run** `python -I bench.py run zig/gte` — Expected: PASS in O0, Osafe, Os, O2.
- [ ] **Step 4: Commit** `zig: gte ports psyqo's GTE kernels (MIC-45)`.

### Task 4: Hardware disc

**Files:**
- Modify: `ps1bench/cli.py` (`ISO_TESTS`), `README.md` and `iso/README.md` (default list), `docs/hardware-runs.md` (pending row), `selftest/test_cli.py` if it pins `ISO_TESTS`.

- [ ] **Step 1:** Add `"examples/psyqo-gte"` and `"zig/gte"` to `ISO_TESTS`; update a selftest pinning the default list first if one exists (RED→GREEN).
- [ ] **Step 2: Run** `python -I bench.py iso` — Expected: image built, every variant PASS in PCSX-Redux, canary reported. A memory-limit or printf refusal is a finding: shrink the test, don't relax the check.
- [ ] **Step 3:** Add a `docs/hardware-runs.md` row for both tests: "pending CD-R (MIC-40 session)".
- [ ] **Step 4: Commit** `iso: GTE tests on the hardware disc (MIC-45)`.

### Task 5: Cycle baseline

**Files:**
- Create: `docs/gte-baseline.md`
- Modify: `baseline/` (via `report --save`), `README.md` link

- [ ] **Step 1: Run** `python -I bench.py run` (whole suite) — Expected: all PASS except known skips; then `python -I bench.py report --save`.
- [ ] **Step 2: Write `docs/gte-baseline.md`** — per level for `examples/psyqo-gte`: GCC cycles, clang cycles, delta %, text bytes, NOPs; `zig/gte` cycles per mode for reference; a "Findings" list naming each level where clang is slower and the instruction-level cause seen in the disassembly (e.g. delay slots left as `nop` after psyqo's inline asm).
- [ ] **Step 3: Commit** `baseline: GTE cycles against GCC (MIC-45)` with `baseline/` and the doc.
