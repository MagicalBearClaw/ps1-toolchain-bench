# ps1bench report

Deltas are clang against GCC; positive means bigger or slower.

| Test | Opt | Status | GCC text | GCC data | GCC cycles | Δ text | Δ data | Δ cycles | Notes |
|---|---|---|---:|---:|---:|---:|---:|---:|---|
| micro/atomics | -Os | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/atomics | -O2 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/clear-cache | -Os | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/clear-cache | -O2 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/delay-slots | -Os | PASS | 844 | 196 | 511,700 | +28.4% | +0.0% | -27.7% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/delay-slots | -O2 | PASS | 860 | 196 | 513,671 | +63.3% | +0.0% | -30.3% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/float-ops | -Os | PASS | 25,052 | 388 | 695,146 | -36.7% | -89.7% | +14.6% | over threshold: cycles |
| micro/float-ops | -O2 | PASS | 23,772 | 388 | 686,846 | -32.3% | -89.7% | +16.0% | over threshold: cycles |
| micro/hello | -Os | PASS | 172 | 52 | 124,965 | +0.0% | +0.0% | +0.0% |  |
| micro/hello | -O2 | PASS | 172 | 52 | 124,965 | +0.0% | +0.0% | +0.0% |  |
| micro/int-libcalls | -Os | PASS | 8,348 | 516 | 122,703,362 | -41.4% | -46.5% | +0.1% |  |
| micro/int-libcalls | -O2 | PASS | 8,348 | 516 | 122,694,565 | -4.4% | -46.5% | +0.1% |  |
| micro/load-delay | -Os | PASS | 876 | 40 | 281,277 | +5.5% | +0.0% | +4.9% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/load-delay | -O2 | PASS | 892 | 40 | 270,212 | +25.1% | +2590.0% | -3.6% | over threshold: text, data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/mult-div | -Os | PASS | 748 | 56 | 311,911 | +21.4% | +0.0% | +11.2% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/mult-div | -O2 | PASS | 764 | 56 | 324,148 | +25.1% | +0.0% | +1.4% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/sched | -Os | PASS | 652 | 56 | 701,226 | +12.3% | +0.0% | -1.5% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/sched | -O2 | PASS | 668 | 56 | 628,382 | +69.5% | -28.6% | -27.9% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/section-gc | -Os | PASS | 284 | 360 | 120,673 | +5.6% | -1.1% | +0.2% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/section-gc | -O2 | PASS | 284 | 360 | 120,073 | +5.6% | -1.1% | +0.7% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/size-addressing | -Os | PASS | 684 | 88 | 200,714 | +16.4% | +0.0% | +6.4% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/size-addressing | -O2 | PASS | 684 | 88 | 199,914 | +16.4% | +0.0% | +6.8% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/small-copies | -Os | PASS | 1,500 | 36 | 548,283 | +61.9% | +0.0% | +4.6% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/small-copies | -O2 | PASS | 2,396 | 36 | 388,068 | +116.9% | +0.0% | +24.8% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/small-data | -Os | PASS | 796 | 52 | 1,258,489 | +12.1% | +7.7% | -4.0% | over threshold: text, data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/small-data | -O2 | PASS | 796 | 52 | 1,231,492 | +12.1% | +7.7% | -1.9% | over threshold: text, data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/smoke-asm | -Os | PASS | 80 | 16 | 73,993 | +0.0% | +0.0% | +0.0% |  |
| micro/smoke-asm | -O2 | PASS | 80 | 16 | 73,993 | +0.0% | +0.0% | +0.0% |  |
| micro/softfloat | -Os | PASS | 28,172 | 932 | 331,657,644 | -30.4% | -39.1% | +0.1% |  |
| micro/softfloat | -O2 | PASS | 28,508 | 932 | 331,579,390 | -28.6% | -67.8% | +0.1% |  |
| micro/tail-calls | -Os | PASS | 540 | 40 | 430,717 | +38.5% | +0.0% | +17.8% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/tail-calls | -O2 | PASS | 572 | 40 | 425,767 | +86.7% | +0.0% | +18.9% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/unaligned | -Os | PASS | 700 | 40 | 240,263 | +4.6% | +0.0% | +4.4% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/unaligned | -O2 | PASS | 684 | 40 | 235,081 | +49.1% | +0.0% | +6.7% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| suites/coremark | -Os | PASS | 7,468 | 1,436 | 12,873,171 | +9.4% | +6.7% | +10.6% | over threshold: text, data, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| suites/coremark | -O2 | PASS | 10,876 | 1,932 | 10,520,698 | -15.7% | +6.4% | +22.1% | over threshold: data, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| suites/dhrystone | -Os | PASS | 10,572 | 1,920 | 29,777,167 | +3.9% | -21.5% | +1.8% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| suites/dhrystone | -O2 | PASS | 10,764 | 1,920 | 23,127,168 | +2.8% | -21.5% | +2.4% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-gpdplayer | -Os | PASS | 2,724 | 16,964 | 1,585,215 | +21.1% | +0.2% | +3.4% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-gpdplayer | -O2 | PASS | 3,060 | 16,964 | 1,515,166 | +44.4% | +0.1% | -16.3% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-gpdplayer-demo | -Os | PASS | 2,468 | 16,964 | – | +20.7% | +0.1% | – | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-gpdplayer-demo | -O2 | PASS | 2,804 | 16,964 | – | +42.2% | -0.0% | – | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-lz4 | -Os | PASS | 844 | 24,084 | 3,315,944 | +11.4% | +0.0% | -2.2% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-lz4 | -O2 | PASS | 924 | 24,084 | 2,972,724 | +27.7% | -0.1% | +8.7% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-modplayer | -Os | PASS | 6,076 | 23,676 | 27,577,250 | +41.1% | +0.1% | +1.4% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-modplayer | -O2 | PASS | 7,500 | 23,676 | 27,112,597 | +22.0% | +0.0% | +1.7% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-modplayer-demo | -Os | PASS | 6,604 | 23,660 | – | +40.9% | +0.1% | – | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-modplayer-demo | -O2 | PASS | 8,188 | 23,676 | – | +15.2% | +0.1% | – | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-psmplayer | -Os | PASS | 5,404 | 494,712 | 10,328,387 | +16.9% | +0.0% | -0.2% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-psmplayer | -O2 | PASS | 5,996 | 494,712 | 9,755,088 | +24.5% | +0.0% | +3.4% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psn00b-gte | -Os | PASS | 2,084 | 220 | 651,546 | +20.7% | +0.0% | -0.1% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psn00b-gte | -O2 | PASS | 2,444 | 196 | 652,326 | +40.6% | +16.3% | -3.8% | over threshold: text, data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psn00b-lzp | -Os | PASS | 3,436 | 39,098 | 38,814,249 | +21.0% | +0.0% | -6.7% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psn00b-lzp | -O2 | PASS | 4,444 | 40,122 | 33,241,294 | -2.9% | -0.1% | +9.1% | over threshold: cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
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

Code columns are GCC / clang, counted in the test's own C functions as linked: filled slots are delay slots that hold something other than a NOP, and frames are functions that move the stack pointer.

| Test | Opt | Instructions | NOPs | Filled slots | Load NOPs | HI/LO NOPs | Frames |
|---|---|---:|---:|---:|---:|---:|---:|
| micro/atomics | -Os | – / 5,176 | – / 508 | – / 64% | – / 314 | – / 0 | – / 10 |
| micro/atomics | -O2 | – / 5,388 | – / 563 | – / 61% | – / 335 | – / 0 | – / 9 |
| micro/clear-cache | -Os | – / 51 | – / 2 | – / 71% | – / 0 | – / 0 | – / 1 |
| micro/clear-cache | -O2 | – / 51 | – / 2 | – / 71% | – / 0 | – / 0 | – / 1 |
| micro/delay-slots | -Os | 182 / 242 | 15 / 23 | 63% / 55% | 0 / 5 | 0 / 0 | 3 / 3 |
| micro/delay-slots | -O2 | 185 / 322 | 18 / 25 | 61% / 68% | 1 / 5 | 0 / 0 | 3 / 3 |
| micro/float-ops | -Os | 428 / 506 | 5 / 20 | 93% / 94% | 1 / 17 | 0 / 0 | 5 / 5 |
| micro/float-ops | -O2 | 444 / 559 | 6 / 25 | 89% / 95% | 0 / 22 | 0 / 0 | 5 / 5 |
| micro/hello | -Os | 13 / 14 | 1 / 1 | 67% / 67% | 0 / 0 | 0 / 0 | 1 / 1 |
| micro/hello | -O2 | 13 / 14 | 1 / 1 | 67% / 67% | 0 / 0 | 0 / 0 | 1 / 1 |
| micro/int-libcalls | -Os | 238 / 533 | 11 / 32 | 83% / 72% | 0 / 7 | 3 / 12 | 1 / 1 |
| micro/int-libcalls | -O2 | 292 / 1,307 | 12 / 56 | 86% / 73% | 1 / 22 | 3 / 12 | 1 / 1 |
| micro/load-delay | -Os | 188 / 201 | 11 / 20 | 75% / 57% | 6 / 11 | 0 / 0 | 1 / 1 |
| micro/load-delay | -O2 | 194 / 249 | 7 / 17 | 73% / 81% | 1 / 11 | 0 / 0 | 1 / 1 |
| micro/mult-div | -Os | 156 / 196 | 6 / 9 | 75% / 68% | 1 / 2 | 0 / 1 | 1 / 1 |
| micro/mult-div | -O2 | 161 / 210 | 4 / 12 | 80% / 64% | 0 / 3 | 0 / 1 | 1 / 1 |
| micro/sched | -Os | 133 / 152 | 4 / 9 | 73% / 60% | 0 / 3 | 0 / 0 | 1 / 1 |
| micro/sched | -O2 | 136 / 253 | 5 / 21 | 67% / 82% | 0 / 15 | 0 / 0 | 1 / 1 |
| micro/section-gc | -Os | 41 / 47 | 2 / 3 | 86% / 86% | 1 / 2 | 0 / 0 | 1 / 1 |
| micro/section-gc | -O2 | 41 / 47 | 2 / 3 | 86% / 86% | 1 / 2 | 0 / 0 | 1 / 1 |
| micro/size-addressing | -Os | 142 / 169 | 5 / 15 | 93% / 93% | 4 / 14 | 0 / 0 | 2 / 2 |
| micro/size-addressing | -O2 | 140 / 169 | 3 / 15 | 93% / 93% | 2 / 14 | 0 / 0 | 2 / 2 |
| micro/small-copies | -Os | 328 / 559 | 7 / 50 | 95% / 60% | 5 / 38 | 0 / 0 | 4 / 4 |
| micro/small-copies | -O2 | 570 / 1,271 | 4 / 223 | 96% / 53% | 3 / 216 | 0 / 0 | 2 / 2 |
| micro/small-data | -Os | 171 / 192 | 21 / 31 | 77% / 32% | 16 / 18 | 0 / 0 | 2 / 2 |
| micro/small-data | -O2 | 171 / 194 | 11 / 31 | 72% / 38% | 4 / 18 | 0 / 0 | 2 / 2 |
| micro/smoke-asm | -Os | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 | – / – |
| micro/smoke-asm | -O2 | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 | – / – |
| micro/softfloat | -Os | 590 / 758 | 36 / 65 | 75% / 68% | 2 / 21 | 0 / 0 | 1 / 5 |
| micro/softfloat | -O2 | 674 / 946 | 45 / 61 | 74% / 71% | 8 / 17 | 0 / 0 | 1 / 5 |
| micro/tail-calls | -Os | 105 / 156 | 8 / 18 | 67% / 62% | 0 / 7 | 0 / 0 | 2 / 7 |
| micro/tail-calls | -O2 | 112 / 237 | 7 / 26 | 72% / 63% | 0 / 8 | 0 / 7 | 2 / 7 |
| micro/unaligned | -Os | 146 / 152 | 12 / 19 | 57% / 50% | 6 / 12 | 0 / 0 | 1 / 1 |
| micro/unaligned | -O2 | 143 / 226 | 10 / 19 | 57% / 85% | 4 / 12 | 0 / 0 | 1 / 1 |
| suites/coremark | -Os | 1,836 / 2,015 | 161 / 263 | 77% / 63% | 77 / 137 | 3 / 0 | 14 / 14 |
| suites/coremark | -O2 | 2,691 / 2,263 | 177 / 285 | 79% / 65% | 86 / 139 | 1 / 0 | 12 / 9 |
| suites/dhrystone | -Os | 781 / 905 | 35 / 78 | 86% / 77% | 14 / 42 | 0 / 0 | 5 / 5 |
| suites/dhrystone | -O2 | 837 / 933 | 34 / 84 | 91% / 78% | 19 / 51 | 0 / 0 | 5 / 4 |
| examples/nugget-gpdplayer | -Os | 643 / 786 | 60 / 101 | 69% / 54% | 20 / 45 | 0 / 0 | 8 / 7 |
| examples/nugget-gpdplayer | -O2 | 727 / 1,066 | 58 / 116 | 74% / 62% | 21 / 54 | 0 / 0 | 6 / 6 |
| examples/nugget-gpdplayer-demo | -Os | 579 / 707 | 52 / 95 | 71% / 55% | 19 / 44 | 0 / 0 | 8 / 6 |
| examples/nugget-gpdplayer-demo | -O2 | 662 / 957 | 55 / 112 | 72% / 62% | 20 / 53 | 0 / 0 | 6 / 5 |
| examples/nugget-lz4 | -Os | 181 / 204 | 9 / 19 | 67% / 61% | 0 / 8 | 0 / 0 | 1 / 1 |
| examples/nugget-lz4 | -O2 | 202 / 267 | 5 / 19 | 85% / 66% | 0 / 7 | 0 / 0 | 1 / 1 |
| examples/nugget-modplayer | -Os | 1,490 / 2,113 | 137 / 280 | 73% / 55% | 59 / 157 | 11 / 5 | 4 / 6 |
| examples/nugget-modplayer | -O2 | 1,847 / 2,257 | 152 / 294 | 76% / 58% | 61 / 166 | 21 / 8 | 4 / 5 |
| examples/nugget-modplayer-demo | -Os | 1,623 / 2,298 | 150 / 305 | 71% / 53% | 63 / 171 | 11 / 5 | 4 / 6 |
| examples/nugget-modplayer-demo | -O2 | 2,017 / 2,329 | 165 / 307 | 75% / 53% | 67 / 162 | 21 / 8 | 4 / 5 |
| examples/nugget-psmplayer | -Os | 1,320 / 1,548 | 144 / 200 | 65% / 50% | 67 / 107 | 10 / 2 | 8 / 9 |
| examples/nugget-psmplayer | -O2 | 1,471 / 1,838 | 137 / 234 | 66% / 47% | 55 / 120 | 8 / 8 | 8 / 8 |
| examples/psn00b-gte | -Os | 286 / 393 | 8 / 24 | 87% / 74% | 1 / 12 | 0 / 0 | 2 / 3 |
| examples/psn00b-gte | -O2 | 386 / 633 | 8 / 36 | 89% / 76% | 2 / 27 | 0 / 0 | 2 / 3 |
| examples/psn00b-lzp | -Os | 828 / 1,009 | 61 / 111 | 78% / 69% | 29 / 63 | 0 / 0 | 5 / 5 |
| examples/psn00b-lzp | -O2 | 1,080 / 1,051 | 73 / 114 | 74% / 69% | 30 / 67 | 0 / 0 | 5 / 4 |
| hazard/noreorder-old-value | -Os | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 | – / – |
| hazard/noreorder-old-value | -O2 | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 | – / – |
| zig/atomics | -Os | – / 81 | – / 10 | – / 71% | – / 6 | – / 0 | – / 4 |
| zig/atomics | -O2 | – / 81 | – / 10 | – / 71% | – / 6 | – / 0 | – / 4 |
| zig/c-abi | -Os | 4,954 / 8,479 | 247 / 750 | 86% / 70% | 112 / 434 | 0 / 0 | 152 / 125 |
| zig/c-abi | -O2 | 7,785 / 11,783 | 439 / 1,221 | 90% / 47% | 321 / 482 | 0 / 0 | 90 / 126 |
| zig/div-zero | -Os | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/div-zero | -O2 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/hello | -Os | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/hello | -O2 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/smoke | -Os | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/smoke | -O2 | – / – | – / – | – / – | – / – | – / – | – / – |

## Runtime libraries

Cycles of GCC's code linked with each runtime library, against libgcc (the gcc variant). Only tests that build gcc-rt or gcc-zig are listed.

| Test | Opt | libgcc cycles | Δ compiler-rt | Δ Zig compiler_rt |
|---|---|---:|---:|---:|
| micro/float-ops | -Os | 695,146 | +21.6% | +26.4% |
| micro/float-ops | -O2 | 686,846 | +11.9% | +20.9% |
| micro/hello | -Os | 124,965 | +0.0% | +0.0% |
| micro/hello | -O2 | 124,965 | +0.0% | +0.0% |
| micro/int-libcalls | -Os | 122,703,362 | +0.3% | +0.1% |
| micro/int-libcalls | -O2 | 122,694,565 | +0.3% | +0.1% |
| micro/smoke-asm | -Os | 73,993 | +0.0% | +0.0% |
| micro/smoke-asm | -O2 | 73,993 | +0.0% | +0.0% |
| micro/softfloat | -Os | 331,657,644 | +0.1% | +0.2% |
| micro/softfloat | -O2 | 331,579,390 | +0.1% | +0.1% |
| hazard/noreorder-old-value | -Os | 33 | +0.0% | +0.0% |
| hazard/noreorder-old-value | -O2 | 33 | +0.0% | +0.0% |
| zig/c-abi | -Os | 271,458 | +0.3% | +0.9% |
| zig/c-abi | -O2 | 215,789 | +0.4% | +0.9% |
