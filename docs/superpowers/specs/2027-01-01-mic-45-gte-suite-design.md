# MIC-45: GTE test suite — design

## Intent

Prove that GTE code built by the PS1 LLVM fork is correct and record how fast
it is against nugget's GCC, before M5 (MIC-59, GTE intrinsics) starts changing
it. The hard rule from the project applies: clang may not produce slower PS1
code than GCC. This ticket measures; a gap it finds is filed as an M5 bug.

## Goals

- Run psyqo's GTE kernels — rotate, translate, project, nclip, avsz — built
  with GCC and with clang, and a Zig port of them, in PCSX-Redux with identical
  results.
- Put the tests on the hardware disc (`bench iso`) and pass there in the
  emulator.
- Record GCC vs clang cycles as the M5 baseline.

## Non-goals

- No LLVM changes. A clang slowdown found here becomes a new ticket.
- No C translation of psyqo. The headers are used unmodified.
- No console run in this ticket: it joins the MIC-40 disc session, which waits
  for CD-Rs. `docs/hardware-runs.md` gets a row marked pending.

## Approaches

- **A. C++ in the harness, psyqo headers unmodified (chosen by the user).**
  Tests the real code and gives clang++ a psx path. Costs C++ support in the
  harness and clang borrowing GCC's libstdc++ headers.
- B. Translate the kernels to C. Smaller, but not psyqo as shipped and no
  clang++ coverage.

## Design

**Harness C++.** `.cpp` sources are built with `<prefix>g++` and `clang++`.
Flags: each compiler's C flags plus nugget's psyqo C++ flags, `-std=c++20
-fno-exceptions -fno-rtti`, and `-I` for nugget's `third_party/EASTL/include`
and `third_party/EABase/include/Common`. clang also gets `-nostdinc++` and
`-isystem` for GCC's libstdc++ directories (`mipsel-none-elf/include/c++/<ver>`
and its `mipsel-none-elf` subdirectory), found from the GCC prefix, and
`-Wno-deprecated-builtins` (EASTL's type traits). `.cpp` files are picked up by
default like `.c` files, count as the test's own code in the code metrics and in
the disc's printf check, and link with no C++ runtime (tests must not need
static constructors).

**`examples/psyqo-gte`.** `main.cpp` includes `psyqo/gte-kernels.hh` and
`psyqo/gte-registers.hh`. It loads fixed matrices and vectors through psyqo's
register accessors and runs: rotate (`rt`), translate (`rtv0tr`), project
(`rtps`, `rtpt`), `nclip`, `avsz3`, `avsz4`, printing every result register and
FLAG. The whole batch runs 256 times before printing, so GTE code dominates the
cycle count. Variants: `gcc`, `clang`; levels `Os`, `O2`. `expected.txt` is what
`host_model.c` prints: the same inputs through a GTE model written from psx-spx,
reusing the psn00b-gte model's divide and MVMVA.

**`zig/gte`.** The same kernels and inputs in Zig, printing the same
`expected.txt`, in all four Zig modes (`gcc-zig`). Commands are written as
`cop2 <word>`, as psyqo itself writes them: the Zig fork's LLVM predates MIC-43,
so the names are not available to it yet (my call).

**Disc.** Both tests join `bench iso`'s default list and must pass the
launcher's memory and printf checks and the emulator-booted disc.

**Baseline.** `report --save` records both tests. `docs/gte-baseline.md` gives
the GCC and clang cycles, text size and NOPs per level, as the reference for
MIC-59, and names any level where clang is slower.

## Spike findings (2027-01-01)

Both compilers build the two headers as shipped. On a toy function (three
writes, `nclip`, `rt`, a Safe read) clang emitted 14 instructions to GCC's 12:
gas moved psyqo's explicit `nop` after `mfc2` into the `jr` delay slot and
placed an `addu` in an mtc2 hazard slot, where clang padded with `nop`s.

## Left to the builder

Input values, print format, how the C++ flags are factored in `build.py`, and
the self-tests for the new build paths.
