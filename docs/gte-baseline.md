# GTE baseline (MIC-45)

The reference for M5's GTE work (MIC-59): how fast clang's code for psyqo's GTE
kernels is against nugget's GCC 16.2, before any GTE-specific optimization.
The project rule is that clang may not be slower than GCC on the PS1.

Measured 2027-01-01 with the LLVM fork at `ps1/main` 5490504 and the Zig fork
built against it. Run: `python -I bench.py run examples/psyqo-gte zig/gte`.

## examples/psyqo-gte

psyqo's `gte-kernels.hh` and `gte-registers.hh`, unmodified: ten kernels
(rotate, translate, rotate with lm=1, a saturating rotate, `rtps`, a clipped
`rtps`, `rtpt`, `nclip`, `avsz3`, `avsz4`) with every result register and FLAG
read back, 16384 times.

| Level | GCC cycles | clang cycles | Δ | GCC cycles/pass | clang cycles/pass | Text GCC / clang | Instructions | NOPs |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| -Os | 23,605,933 | 20,049,762 | -15.1% | 907 | 690 | 1,404 / 1,772 | 320 / 412 | 56 / 91 |
| -O2 | 20,098,907 | 20,049,804 | -0.2% | 693 | 690 | 1,756 / 1,772 | 409 / 415 | 93 / 92 |

The totals include about 8.74M cycles of printing the results, the same for
both compilers. Cycles per pass come from runs at 256 and 2560 passes, and
predict the 16384-pass totals to within 2 cycles. Instructions and NOPs count the test's
own functions.

clang is at parity with GCC at -O2 and faster at -Os, where GCC keeps the
test's `save` and `vertex` helpers out of line and calls them; clang inlines
them at both levels. clang's -Os text is 26% larger than GCC's.

## zig/gte

The same kernels in Zig (`gcc-zig`: Zig code, GCC runtime). There is no GCC
build to compare with; the numbers are for tracking Zig across changes.

| Mode | Cycles | Text |
|---|---:|---:|
| Debug (-O0) | 36,706,480 | 30,240 |
| ReleaseSafe (-Osafe) | 18,422,070 | 10,448 |
| ReleaseSmall (-Os) | 18,402,603 | 4,240 |
| ReleaseFast (-O2) | 18,392,272 | 6,256 |

## Findings

- **Struct-field reload under `-fno-strict-aliasing`.** The first version of
  the test kept a counter in the result struct and indexed arrays in the same
  struct with it. clang reloaded the counter from memory after every store to
  those arrays; GCC kept it in a register. clang took 2813 cycles per pass to
  GCC's 1272. The test now uses a local index. The gap itself is an M5 issue.
- **clang++ mangles `main` on psx.** The psx driver defaults to
  `-ffreestanding`, and clang does not treat `main` as special in
  freestanding C++, so crt0 cannot find it. GCC does not mangle it. psyqo's
  own `main` would not link with clang++. The test declares
  `extern "C" int main()`.
- **Not a GTE finding, but found here:** the Zig fork rebuilt against current
  LLVM fails `zig/c-abi` at ReleaseSafe and ReleaseFast. The Zig callee for an
  11-byte struct loads bytes of an incoming argument slot before the store
  that spills the register into it. It passed with the 2026-12-19 LLVM.
  Fixed in MIC-171: the spill of the word that reaches past the 11-byte
  object told alias analysis it was a 4-byte access to that object, which
  AA reads as "no alias". `baseline/` was re-saved after the fix.
