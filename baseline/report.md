# ps1bench report

Deltas are clang against GCC; positive means bigger or slower.

| Test | Opt | Status | GCC text | GCC data | GCC cycles | Δ text | Δ data | Δ cycles | Notes |
|---|---|---|---:|---:|---:|---:|---:|---:|---|
| micro/atomics | -Os | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/atomics | -O2 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/clear-cache | -Os | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/clear-cache | -O2 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/hello | -Os | PASS | 172 | 52 | 124,965 | +0.0% | +0.0% | +0.0% |  |
| micro/hello | -O2 | PASS | 172 | 52 | 124,965 | +0.0% | +0.0% | +0.0% |  |
| micro/int-libcalls | -Os | PASS | 8,348 | 516 | 122,703,362 | -41.4% | -46.5% | +0.1% |  |
| micro/int-libcalls | -O2 | PASS | 8,348 | 516 | 122,694,565 | -4.4% | -46.5% | +0.1% |  |
| micro/smoke-asm | -Os | PASS | 80 | 16 | 73,993 | +0.0% | +0.0% | +0.0% |  |
| micro/smoke-asm | -O2 | PASS | 80 | 16 | 73,993 | +0.0% | +0.0% | +0.0% |  |
| micro/softfloat | -Os | PASS | 28,172 | 932 | 331,657,644 | -30.4% | -39.1% | +0.1% |  |
| micro/softfloat | -O2 | PASS | 28,508 | 932 | 331,579,390 | -28.6% | -67.8% | +0.1% |  |
| hazard/noreorder-old-value | -Os | PASS | 64 | 4 | 33 | +0.0% | +0.0% | +0.0% |  |
| hazard/noreorder-old-value | -O2 | PASS | 64 | 4 | 33 | +0.0% | +0.0% | +0.0% |  |
| zig/atomics | -Os | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| zig/atomics | -O2 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| zig/c-abi | -Os | PASS | 52,028 | 1,192 | 271,458 | +24.4% | +335.2% | -6.1% | over threshold: text, data |
| zig/c-abi | -O2 | PASS | 83,628 | 1,192 | 215,789 | +17.4% | +280.2% | -3.0% | over threshold: text, data |
| zig/div-zero | -Os | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/div-zero | -O2 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/hello | -Os | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/hello | -O2 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/smoke | -Os | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/smoke | -O2 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |

## Code

Code columns are GCC / clang, counted in the test's own C functions as linked: filled slots are delay slots that hold something other than a NOP.

| Test | Opt | Instructions | NOPs | Filled slots | Load NOPs | HI/LO NOPs |
|---|---|---:|---:|---:|---:|---:|
| micro/atomics | -Os | – / 5,176 | – / 508 | – / 64% | – / 314 | – / 0 |
| micro/atomics | -O2 | – / 5,388 | – / 563 | – / 61% | – / 335 | – / 0 |
| micro/clear-cache | -Os | – / 51 | – / 2 | – / 71% | – / 0 | – / 0 |
| micro/clear-cache | -O2 | – / 51 | – / 2 | – / 71% | – / 0 | – / 0 |
| micro/hello | -Os | 13 / 14 | 1 / 1 | 67% / 67% | 0 / 0 | 0 / 0 |
| micro/hello | -O2 | 13 / 14 | 1 / 1 | 67% / 67% | 0 / 0 | 0 / 0 |
| micro/int-libcalls | -Os | 238 / 533 | 11 / 32 | 83% / 72% | 0 / 7 | 3 / 12 |
| micro/int-libcalls | -O2 | 292 / 1,307 | 12 / 56 | 86% / 73% | 1 / 22 | 3 / 12 |
| micro/smoke-asm | -Os | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 |
| micro/smoke-asm | -O2 | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 |
| micro/softfloat | -Os | 590 / 758 | 36 / 65 | 75% / 68% | 2 / 21 | 0 / 0 |
| micro/softfloat | -O2 | 674 / 946 | 45 / 61 | 74% / 71% | 8 / 17 | 0 / 0 |
| hazard/noreorder-old-value | -Os | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 |
| hazard/noreorder-old-value | -O2 | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 |
| zig/atomics | -Os | – / 81 | – / 10 | – / 71% | – / 6 | – / 0 |
| zig/atomics | -O2 | – / 81 | – / 10 | – / 71% | – / 6 | – / 0 |
| zig/c-abi | -Os | 4,954 / 8,479 | 247 / 750 | 86% / 70% | 112 / 434 | 0 / 0 |
| zig/c-abi | -O2 | 7,785 / 11,783 | 439 / 1,221 | 90% / 47% | 321 / 482 | 0 / 0 |
| zig/div-zero | -Os | – / – | – / – | – / – | – / – | – / – |
| zig/div-zero | -O2 | – / – | – / – | – / – | – / – | – / – |
| zig/hello | -Os | – / – | – / – | – / – | – / – | – / – |
| zig/hello | -O2 | – / – | – / – | – / – | – / – | – / – |
| zig/smoke | -Os | – / – | – / – | – / – | – / – | – / – |
| zig/smoke | -O2 | – / – | – / – | – / – | – / – | – / – |
