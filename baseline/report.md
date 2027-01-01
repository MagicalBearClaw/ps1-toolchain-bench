# ps1bench report

Deltas are clang against GCC; positive means bigger or slower.

| Test | Opt | Status | GCC text | GCC data | GCC cycles | Δ text | Δ data | Δ cycles | Notes |
|---|---|---|---:|---:|---:|---:|---:|---:|---|
| micro/atomics | -Os | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/atomics | -O2 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/clear-cache | -Os | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/clear-cache | -O2 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| micro/delay-slots | -Os | PASS | 844 | 196 | 511,700 | +3.8% | +0.0% | -33.0% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/delay-slots | -O2 | PASS | 860 | 196 | 513,671 | +39.1% | +0.0% | -33.7% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/float-ops | -Os | PASS | 25,052 | 388 | 695,146 | -39.0% | -89.7% | +8.6% | over threshold: cycles |
| micro/float-ops | -O2 | PASS | 23,772 | 388 | 686,846 | -34.9% | -89.7% | +10.0% | over threshold: cycles |
| micro/hello | -Os | PASS | 172 | 52 | 124,965 | +0.0% | +0.0% | +0.0% |  |
| micro/hello | -O2 | PASS | 172 | 52 | 124,965 | +0.0% | +0.0% | +0.0% |  |
| micro/int-libcalls | -Os | PASS | 8,348 | 516 | 122,703,362 | -42.4% | -46.5% | +0.1% |  |
| micro/int-libcalls | -O2 | PASS | 8,348 | 516 | 122,694,565 | -6.1% | -46.5% | +0.1% |  |
| micro/load-delay | -Os | PASS | 876 | 40 | 281,277 | +1.8% | +0.0% | -1.4% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/load-delay | -O2 | PASS | 892 | 40 | 270,212 | +21.5% | +2590.0% | -9.1% | over threshold: text, data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/mult-div | -Os | PASS | 748 | 56 | 311,911 | +15.0% | +0.0% | +3.8% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/mult-div | -O2 | PASS | 764 | 56 | 324,148 | +18.8% | +0.0% | -4.8% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/sched | -Os | PASS | 652 | 56 | 701,226 | +7.4% | +0.0% | -13.7% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/sched | -O2 | PASS | 668 | 56 | 628,382 | +59.9% | -28.6% | -32.4% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/section-gc | -Os | PASS | 284 | 360 | 120,673 | +0.0% | -1.1% | -0.5% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/section-gc | -O2 | PASS | 284 | 360 | 120,073 | +0.0% | -1.1% | +0.0% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/size-addressing | -Os | PASS | 684 | 88 | 200,714 | +0.0% | +0.0% | -0.6% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/size-addressing | -O2 | PASS | 684 | 88 | 199,914 | +0.0% | +0.0% | -0.2% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/small-copies | -Os | PASS | 1,500 | 36 | 548,283 | +52.3% | +0.0% | -6.6% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/small-copies | -O2 | PASS | 2,396 | 36 | 388,068 | +97.5% | +0.0% | +9.3% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/small-data | -Os | PASS | 796 | 52 | 1,258,489 | +4.0% | +7.7% | -12.4% | over threshold: data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/small-data | -O2 | PASS | 796 | 52 | 1,231,492 | +6.0% | +7.7% | -10.5% | over threshold: text, data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/smoke-asm | -Os | PASS | 80 | 16 | 73,993 | +0.0% | +0.0% | +0.0% |  |
| micro/smoke-asm | -O2 | PASS | 80 | 16 | 73,993 | +0.0% | +0.0% | +0.0% |  |
| micro/softfloat | -Os | PASS | 28,172 | 932 | 331,657,644 | -33.0% | -39.1% | +0.0% |  |
| micro/softfloat | -O2 | PASS | 28,508 | 932 | 331,579,390 | -31.1% | -67.8% | +0.1% |  |
| micro/tail-calls | -Os | PASS | 540 | 40 | 430,717 | +32.6% | +0.0% | +14.8% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/tail-calls | -O2 | PASS | 572 | 40 | 425,767 | +75.5% | +0.0% | +15.9% | over threshold: text, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/unaligned | -Os | PASS | 700 | 40 | 240,263 | -4.6% | +0.0% | -3.0% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| micro/unaligned | -O2 | PASS | 684 | 40 | 235,081 | +39.8% | +0.0% | -0.9% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| suites/coremark | -Os | PASS | 7,468 | 1,436 | 12,873,171 | +1.9% | +6.7% | +3.5% | over threshold: data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| suites/coremark | -O2 | PASS | 10,876 | 1,932 | 10,520,698 | -20.3% | +6.4% | +13.2% | over threshold: data, cycles; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| suites/dhrystone | -Os | PASS | 10,572 | 1,920 | 29,777,167 | -0.3% | -21.5% | -2.3% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| suites/dhrystone | -O2 | PASS | 10,764 | 1,920 | 23,127,168 | -1.6% | -21.5% | -3.1% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-gpdplayer | -Os | PASS | 2,724 | 16,964 | 1,585,215 | +14.1% | +0.2% | -2.5% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-gpdplayer | -O2 | PASS | 3,060 | 16,964 | 1,515,166 | +36.6% | +0.1% | -20.3% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-gpdplayer-demo | -Os | PASS | 2,468 | 16,964 | – | +14.3% | +0.1% | – | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-gpdplayer-demo | -O2 | PASS | 2,804 | 16,964 | – | +34.8% | -0.0% | – | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-lz4 | -Os | PASS | 844 | 24,084 | 3,315,944 | +5.7% | +0.0% | -8.3% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-lz4 | -O2 | PASS | 924 | 24,084 | 2,972,724 | +24.2% | -0.1% | +1.7% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-modplayer | -Os | PASS | 6,076 | 23,676 | 27,577,250 | +32.4% | +0.1% | -27.7% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-modplayer | -O2 | PASS | 7,500 | 23,676 | 27,112,597 | +16.6% | +0.0% | -27.3% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-modplayer-demo | -Os | PASS | 6,604 | 23,660 | – | +32.7% | +0.1% | – | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-modplayer-demo | -O2 | PASS | 8,188 | 23,676 | – | +10.7% | +0.1% | – | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-psmplayer | -Os | PASS | 5,404 | 494,712 | 10,328,387 | +5.9% | +0.0% | -4.6% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-psmplayer | -O2 | PASS | 5,996 | 494,712 | 9,755,088 | +19.5% | +0.0% | -1.3% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-psyq-cube | -Os | PASS | 24,720 | 26,192 | – | +0.5% | +0.1% | – | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/nugget-psyq-cube | -O2 | PASS | 24,864 | 26,192 | – | +1.5% | +0.1% | – | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psn00b-gte | -Os | PASS | 2,084 | 220 | 651,546 | +18.4% | +0.0% | -1.9% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psn00b-gte | -O2 | PASS | 2,444 | 196 | 652,326 | +37.3% | +16.3% | -5.3% | over threshold: text, data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psn00b-lzp | -Os | PASS | 3,436 | 39,098 | 38,814,249 | +14.0% | +0.0% | -14.9% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psn00b-lzp | -O2 | PASS | 4,444 | 40,122 | 33,241,294 | -7.9% | -0.1% | -0.5% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psyq-libs | -O0 | PASS | 25,936 | 25,808 | 2,171,923 | -0.2% | +0.1% | -0.0% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psyq-libs | -Os | PASS | 25,216 | 25,856 | 2,171,864 | +0.1% | -0.1% | -0.0% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psyq-libs | -O2 | PASS | 25,248 | 25,808 | 2,171,887 | +0.6% | +0.1% | -0.0% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psyqo-gte | -Os | PASS | 1,404 | 404 | 23,605,933 | +26.2% | -19.8% | -15.1% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| examples/psyqo-gte | -O2 | PASS | 1,756 | 372 | 20,098,907 | +0.9% | -12.9% | -0.2% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/cop | -Os | PASS | 1,052 | 244 | 1,541,541 | +3.0% | +0.0% | +0.0% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/cop | -O2 | PASS | 1,068 | 244 | 1,541,538 | +10.5% | -6.6% | -0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/div-checks | -Os | PASS | 1,068 | 228 | 2,017,117 | +6.0% | -7.0% | +0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/div-checks | -O2 | PASS | 1,100 | 228 | 2,016,952 | +84.4% | -7.0% | -0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/div-checks-off | -Os | PASS | 1,036 | 228 | 2,019,047 | +6.2% | -7.0% | +0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/div-checks-off | -O2 | PASS | 1,068 | 228 | 2,018,870 | +86.9% | -7.0% | -0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/div-checks-psyq | -Os | PASS | – | – | – | – | – | – | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test; skipped: gcc: not used by this test |
| hazard/div-checks-psyq | -O2 | PASS | – | – | – | – | – | – | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test; skipped: gcc: not used by this test |
| hazard/exceptions | -Os | PASS | 1,548 | 360 | 4,661,834 | +4.1% | -8.9% | -0.0% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/exceptions | -O2 | PASS | 1,612 | 360 | 4,661,423 | +153.8% | -8.9% | -0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/gte | -Os | PASS | – | – | – | – | – | – | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test; skipped: gcc: not used by this test |
| hazard/gte | -O2 | PASS | – | – | – | – | – | – | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test; skipped: gcc: not used by this test |
| hazard/hilo | -Os | PASS | 1,004 | 128 | 936,887 | +6.4% | +0.0% | -0.2% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/hilo | -O2 | PASS | 1,004 | 128 | 935,696 | +9.6% | +0.0% | -0.1% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/load-delay | -Os | PASS | 1,548 | 408 | 3,106,607 | +5.2% | -3.9% | -0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/load-delay | -O2 | PASS | 1,580 | 408 | 3,106,146 | +33.4% | -35.3% | -0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/mmio-dma | -Os | PASS | 604 | 132 | 592,315 | +10.6% | +0.0% | +0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/mmio-dma | -O2 | PASS | 604 | 132 | 592,227 | +79.5% | +0.0% | -0.0% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| hazard/noreorder-old-value | -Os | PASS | 64 | 4 | 33 | +0.0% | +0.0% | +0.0% |  |
| hazard/noreorder-old-value | -O2 | PASS | 64 | 4 | 33 | +0.0% | +0.0% | +0.0% |  |
| zig/atomics | -O0 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| zig/atomics | -Osafe | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| zig/atomics | -Os | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| zig/atomics | -O2 | PASS | – | – | – | – | – | – | skipped: gcc: not used by this test |
| zig/c-abi | -O0 | PASS | 118,188 | 1,304 | 749,809 | +4.1% | +498.8% | -2.4% | over threshold: data |
| zig/c-abi | -Osafe | PASS | 82,204 | 1,192 | 215,185 | +15.1% | +279.2% | -4.1% | over threshold: text, data |
| zig/c-abi | -Os | PASS | 50,764 | 1,192 | 270,400 | +20.9% | +309.7% | -7.8% | over threshold: text, data |
| zig/c-abi | -O2 | PASS | 82,028 | 1,192 | 214,185 | +15.1% | +278.2% | -4.2% | over threshold: text, data |
| zig/div-zero | -O0 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/div-zero | -Osafe | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/div-zero | -Os | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/div-zero | -O2 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/gte | -O0 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/gte | -Osafe | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/gte | -Os | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/gte | -O2 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/hello | -O0 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/hello | -Osafe | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/hello | -Os | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/hello | -O2 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/smoke | -O0 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/smoke | -Osafe | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/smoke | -Os | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| zig/smoke | -O2 | PASS | – | – | – | – | – | – | skipped: clang: not used by this test; skipped: gcc-rt: not used by this test; skipped: gcc: not used by this test |
| abi/o32-calls | -O0 | PASS | 263,740 | 24,432 | 1,116,432 | +1.3% | +13.9% | -1.3% | over threshold: data; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| abi/o32-calls | -Os | PASS | 159,660 | 20,976 | 645,094 | +9.6% | -6.8% | -4.6% | over threshold: text; skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |
| abi/o32-calls | -O2 | PASS | 233,004 | 17,648 | 565,750 | -6.2% | -10.2% | -3.1% | skipped: gcc-rt: not used by this test; skipped: gcc-zig: not used by this test |

## Code

Code columns are GCC / clang, counted in the test's own C functions as linked: filled slots are delay slots that hold something other than a NOP, and frames are functions that move the stack pointer.

| Test | Opt | Instructions | NOPs | Filled slots | Load NOPs | HI/LO NOPs | Frames |
|---|---|---:|---:|---:|---:|---:|---:|
| micro/atomics | -Os | – / 4,935 | – / 131 | – / 86% | – / 50 | – / 0 | – / 10 |
| micro/atomics | -O2 | – / 5,121 | – / 136 | – / 87% | – / 57 | – / 0 | – / 9 |
| micro/clear-cache | -Os | – / 50 | – / 1 | – / 86% | – / 0 | – / 0 | – / 1 |
| micro/clear-cache | -O2 | – / 50 | – / 1 | – / 86% | – / 0 | – / 0 | – / 1 |
| micro/delay-slots | -Os | 182 / 190 | 15 / 6 | 63% / 85% | 0 / 0 | 0 / 0 | 3 / 3 |
| micro/delay-slots | -O2 | 185 / 269 | 18 / 8 | 61% / 88% | 1 / 0 | 0 / 0 | 3 / 3 |
| micro/float-ops | -Os | 428 / 491 | 5 / 2 | 93% / 96% | 1 / 0 | 0 / 0 | 5 / 5 |
| micro/float-ops | -O2 | 444 / 536 | 6 / 2 | 89% / 97% | 0 / 0 | 0 / 0 | 5 / 5 |
| micro/hello | -Os | 13 / 14 | 1 / 1 | 67% / 67% | 0 / 0 | 0 / 0 | 1 / 1 |
| micro/hello | -O2 | 13 / 14 | 1 / 1 | 67% / 67% | 0 / 0 | 0 / 0 | 1 / 1 |
| micro/int-libcalls | -Os | 238 / 525 | 11 / 19 | 83% / 94% | 0 / 4 | 3 / 12 | 1 / 1 |
| micro/int-libcalls | -O2 | 292 / 1,282 | 12 / 28 | 86% / 95% | 1 / 12 | 3 / 12 | 1 / 1 |
| micro/load-delay | -Os | 188 / 194 | 11 / 10 | 75% / 71% | 6 / 4 | 0 / 0 | 1 / 1 |
| micro/load-delay | -O2 | 194 / 242 | 7 / 9 | 73% / 84% | 1 / 4 | 0 / 0 | 1 / 1 |
| micro/mult-div | -Os | 156 / 185 | 6 / 4 | 75% / 84% | 1 / 0 | 0 / 1 | 1 / 1 |
| micro/mult-div | -O2 | 161 / 198 | 4 / 7 | 80% / 82% | 0 / 0 | 0 / 3 | 1 / 1 |
| micro/sched | -Os | 133 / 145 | 4 / 4 | 73% / 73% | 0 / 0 | 0 / 0 | 1 / 1 |
| micro/sched | -O2 | 136 / 238 | 5 / 7 | 67% / 88% | 0 / 3 | 0 / 0 | 1 / 1 |
| micro/section-gc | -Os | 41 / 41 | 2 / 2 | 86% / 86% | 1 / 1 | 0 / 0 | 1 / 1 |
| micro/section-gc | -O2 | 41 / 41 | 2 / 2 | 86% / 86% | 1 / 1 | 0 / 0 | 1 / 1 |
| micro/size-addressing | -Os | 142 / 140 | 5 / 5 | 93% / 93% | 4 / 4 | 0 / 0 | 2 / 2 |
| micro/size-addressing | -O2 | 140 / 140 | 3 / 5 | 93% / 93% | 2 / 4 | 0 / 0 | 2 / 2 |
| micro/small-copies | -Os | 328 / 522 | 7 / 3 | 95% / 90% | 5 / 0 | 0 / 0 | 4 / 4 |
| micro/small-copies | -O2 | 570 / 1,152 | 4 / 104 | 96% / 93% | 3 / 103 | 0 / 0 | 2 / 2 |
| micro/small-data | -Os | 171 / 178 | 21 / 17 | 77% / 68% | 16 / 11 | 0 / 0 | 2 / 2 |
| micro/small-data | -O2 | 171 / 180 | 11 / 17 | 72% / 71% | 4 / 11 | 0 / 0 | 2 / 2 |
| micro/smoke-asm | -Os | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 | – / – |
| micro/smoke-asm | -O2 | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 | – / – |
| micro/softfloat | -Os | 590 / 730 | 36 / 29 | 75% / 81% | 2 / 3 | 0 / 0 | 1 / 5 |
| micro/softfloat | -O2 | 674 / 916 | 45 / 25 | 74% / 86% | 8 / 3 | 0 / 0 | 1 / 5 |
| micro/tail-calls | -Os | 105 / 150 | 8 / 15 | 67% / 48% | 0 / 0 | 0 / 0 | 2 / 7 |
| micro/tail-calls | -O2 | 112 / 222 | 7 / 15 | 72% / 50% | 0 / 0 | 0 / 0 | 2 / 7 |
| micro/unaligned | -Os | 146 / 137 | 12 / 7 | 57% / 57% | 6 / 1 | 0 / 0 | 1 / 1 |
| micro/unaligned | -O2 | 143 / 210 | 10 / 7 | 57% / 87% | 4 / 1 | 0 / 0 | 1 / 1 |
| suites/coremark | -Os | 1,836 / 1,873 | 161 / 126 | 77% / 81% | 77 / 60 | 3 / 0 | 14 / 14 |
| suites/coremark | -O2 | 2,691 / 2,136 | 177 / 138 | 79% / 81% | 86 / 61 | 1 / 0 | 12 / 9 |
| suites/dhrystone | -Os | 781 / 853 | 35 / 31 | 86% / 87% | 14 / 11 | 0 / 0 | 5 / 5 |
| suites/dhrystone | -O2 | 837 / 877 | 34 / 35 | 91% / 88% | 19 / 16 | 0 / 0 | 5 / 4 |
| examples/nugget-gpdplayer | -Os | 643 / 738 | 60 / 47 | 69% / 79% | 20 / 21 | 0 / 0 | 8 / 7 |
| examples/nugget-gpdplayer | -O2 | 727 / 1,007 | 58 / 49 | 74% / 83% | 21 / 22 | 0 / 0 | 6 / 6 |
| examples/nugget-gpdplayer-demo | -Os | 579 / 665 | 52 / 47 | 71% / 78% | 19 / 22 | 0 / 0 | 8 / 6 |
| examples/nugget-gpdplayer-demo | -O2 | 662 / 904 | 55 / 51 | 72% / 82% | 20 / 23 | 0 / 0 | 6 / 5 |
| examples/nugget-lz4 | -Os | 181 / 194 | 9 / 7 | 67% / 75% | 0 / 0 | 0 / 0 | 1 / 1 |
| examples/nugget-lz4 | -O2 | 202 / 256 | 5 / 7 | 85% / 80% | 0 / 0 | 0 / 0 | 1 / 1 |
| examples/nugget-modplayer | -Os | 1,490 / 1,983 | 137 / 153 | 73% / 75% | 59 / 77 | 11 / 10 | 4 / 6 |
| examples/nugget-modplayer | -O2 | 1,847 / 2,157 | 152 / 159 | 76% / 77% | 61 / 83 | 21 / 10 | 4 / 5 |
| examples/nugget-modplayer-demo | -Os | 1,623 / 2,161 | 150 / 169 | 71% / 75% | 63 / 89 | 11 / 10 | 4 / 6 |
| examples/nugget-modplayer-demo | -O2 | 2,017 / 2,239 | 165 / 180 | 75% / 74% | 67 / 95 | 21 / 10 | 4 / 5 |
| examples/nugget-psmplayer | -Os | 1,320 / 1,400 | 144 / 118 | 65% / 71% | 67 / 60 | 10 / 6 | 8 / 9 |
| examples/nugget-psmplayer | -O2 | 1,471 / 1,763 | 137 / 139 | 66% / 74% | 55 / 77 | 8 / 10 | 8 / 8 |
| examples/nugget-psyq-cube | -Os | 261 / 294 | 6 / 8 | 91% / 88% | 2 / 2 | 0 / 0 | 2 / 1 |
| examples/nugget-psyq-cube | -O2 | 297 / 394 | 4 / 7 | 94% / 92% | 1 / 1 | 0 / 0 | 2 / 0 |
| examples/psn00b-gte | -Os | 286 / 383 | 8 / 10 | 87% / 84% | 1 / 2 | 0 / 0 | 2 / 3 |
| examples/psn00b-gte | -O2 | 386 / 613 | 8 / 16 | 89% / 76% | 2 / 2 | 0 / 5 | 2 / 3 |
| examples/psn00b-lzp | -Os | 828 / 950 | 61 / 44 | 78% / 84% | 29 / 19 | 0 / 0 | 5 / 5 |
| examples/psn00b-lzp | -O2 | 1,080 / 992 | 73 / 47 | 74% / 84% | 30 / 22 | 0 / 0 | 5 / 4 |
| examples/psyq-libs | -O0 | 413 / 403 | 81 / 91 | 0% / 0% | 17 / 26 | 0 / 0 | 5 / 7 |
| examples/psyq-libs | -Os | 233 / 242 | 6 / 3 | 90% / 96% | 1 / 1 | 0 / 0 | 1 / 1 |
| examples/psyq-libs | -O2 | 243 / 282 | 4 / 6 | 93% / 91% | 1 / 1 | 0 / 0 | 1 / 1 |
| examples/psyqo-gte | -Os | 320 / 412 | 56 / 91 | 82% / 83% | 42 / 66 | 0 / 0 | 1 / 1 |
| examples/psyqo-gte | -O2 | 409 / 415 | 93 / 92 | 67% / 75% | 68 / 66 | 0 / 0 | 1 / 1 |
| hazard/cop | -Os | 157 / 165 | 13 / 14 | 68% / 62% | 5 / 4 | 0 / 0 | 3 / 3 |
| hazard/cop | -O2 | 164 / 190 | 13 / 8 | 60% / 83% | 3 / 3 | 0 / 0 | 3 / 3 |
| hazard/div-checks | -Os | 216 / 232 | 23 / 29 | 72% / 54% | 11 / 8 | 0 / 0 | 3 / 4 |
| hazard/div-checks | -O2 | 223 / 455 | 22 / 49 | 63% / 76% | 6 / 37 | 0 / 0 | 3 / 3 |
| hazard/div-checks-off | -Os | 208 / 224 | 23 / 29 | 69% / 50% | 11 / 8 | 0 / 0 | 3 / 4 |
| hazard/div-checks-off | -O2 | 215 / 447 | 22 / 49 | 59% / 74% | 6 / 37 | 0 / 0 | 3 / 3 |
| hazard/div-checks-psyq | -Os | – / 244 | – / 31 | – / 54% | – / 8 | – / 0 | – / 4 |
| hazard/div-checks-psyq | -O2 | – / 467 | – / 51 | – / 74% | – / 37 | – / 0 | – / 3 |
| hazard/exceptions | -Os | 279 / 296 | 20 / 21 | 90% / 83% | 14 / 10 | 0 / 0 | 3 / 4 |
| hazard/exceptions | -O2 | 295 / 913 | 17 / 53 | 86% / 94% | 8 / 47 | 0 / 0 | 3 / 3 |
| hazard/gte | -Os | – / 62 | – / 1 | – / 94% | – / 0 | – / 0 | – / 1 |
| hazard/gte | -O2 | – / 62 | – / 1 | – / 94% | – / 0 | – / 0 | – / 1 |
| hazard/hilo | -Os | 178 / 196 | 9 / 8 | 83% / 75% | 1 / 0 | 3 / 1 | 3 / 3 |
| hazard/hilo | -O2 | 177 / 202 | 6 / 8 | 87% / 78% | 1 / 0 | 1 / 1 | 3 / 3 |
| hazard/load-delay | -Os | 257 / 279 | 12 / 15 | 84% / 80% | 4 / 2 | 1 / 4 | 4 / 5 |
| hazard/load-delay | -O2 | 266 / 397 | 12 / 15 | 88% / 89% | 4 / 2 | 2 / 4 | 4 / 5 |
| hazard/mmio-dma | -Os | 120 / 136 | 8 / 6 | 62% / 76% | 2 / 2 | 0 / 0 | 1 / 1 |
| hazard/mmio-dma | -O2 | 122 / 240 | 8 / 6 | 60% / 71% | 2 / 2 | 0 / 0 | 1 / 2 |
| hazard/noreorder-old-value | -Os | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 | – / – |
| hazard/noreorder-old-value | -O2 | 0 / 0 | 0 / 0 | – / – | 0 / 0 | 0 / 0 | – / – |
| zig/atomics | -O0 | – / 139 | – / 24 | – / 10% | – / 6 | – / 0 | – / 8 |
| zig/atomics | -Osafe | – / 79 | – / 8 | – / 50% | – / 1 | – / 0 | – / 4 |
| zig/atomics | -Os | – / 79 | – / 8 | – / 50% | – / 1 | – / 0 | – / 4 |
| zig/atomics | -O2 | – / 79 | – / 8 | – / 50% | – / 1 | – / 0 | – / 4 |
| zig/c-abi | -O0 | 7,471 / 9,075 | 1,326 / 1,776 | 0% / 0% | 161 / 498 | 1 / 0 | 159 / 167 |
| zig/c-abi | -Osafe | 7,794 / 11,294 | 440 / 681 | 90% / 62% | 321 / 154 | 0 / 0 | 90 / 126 |
| zig/c-abi | -Os | 4,954 / 8,003 | 247 / 194 | 86% / 95% | 112 / 137 | 0 / 0 | 152 / 125 |
| zig/c-abi | -O2 | 7,785 / 11,285 | 439 / 680 | 90% / 62% | 321 / 154 | 0 / 0 | 90 / 126 |
| zig/div-zero | -O0 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/div-zero | -Osafe | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/div-zero | -Os | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/div-zero | -O2 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/gte | -O0 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/gte | -Osafe | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/gte | -Os | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/gte | -O2 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/hello | -O0 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/hello | -Osafe | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/hello | -Os | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/hello | -O2 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/smoke | -O0 | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/smoke | -Osafe | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/smoke | -Os | – / – | – / – | – / – | – / – | – / – | – / – |
| zig/smoke | -O2 | – / – | – / – | – / – | – / – | – / – | – / – |
| abi/o32-calls | -O0 | 65,814 / 66,506 | 14,381 / 14,694 | 0% / 0% | 4,850 / 5,575 | 0 / 0 | 630 / 630 |
| abi/o32-calls | -Os | 39,794 / 43,483 | 1,842 / 2,076 | 87% / 85% | 1,059 / 1,109 | 0 / 0 | 424 / 557 |
| abi/o32-calls | -O2 | 58,129 / 54,348 | 2,076 / 2,237 | 89% / 85% | 1,336 / 1,157 | 0 / 0 | 405 / 544 |

## Runtime libraries

Cycles of GCC's code linked with each runtime library, against libgcc (the gcc variant). Only tests that build gcc-rt or gcc-zig are listed.

| Test | Opt | libgcc cycles | Δ compiler-rt | Δ Zig compiler_rt |
|---|---|---:|---:|---:|
| micro/float-ops | -Os | 695,146 | +16.7% | +16.9% |
| micro/float-ops | -O2 | 686,846 | +6.8% | +15.1% |
| micro/hello | -Os | 124,965 | +0.0% | +0.0% |
| micro/hello | -O2 | 124,965 | +0.0% | +0.0% |
| micro/int-libcalls | -Os | 122,703,362 | +0.3% | +0.1% |
| micro/int-libcalls | -O2 | 122,694,565 | +0.3% | +0.0% |
| micro/smoke-asm | -Os | 73,993 | +0.0% | +0.0% |
| micro/smoke-asm | -O2 | 73,993 | +0.0% | +0.0% |
| micro/softfloat | -Os | 331,657,644 | +0.0% | +0.1% |
| micro/softfloat | -O2 | 331,579,390 | +0.0% | +0.1% |
| hazard/noreorder-old-value | -Os | 33 | +0.0% | +0.0% |
| hazard/noreorder-old-value | -O2 | 33 | +0.0% | +0.0% |
| zig/c-abi | -O0 | 749,809 | +0.1% | +1.5% |
| zig/c-abi | -Osafe | 215,185 | +0.3% | +0.9% |
| zig/c-abi | -Os | 270,400 | +0.3% | +0.8% |
| zig/c-abi | -O2 | 214,185 | +0.3% | +0.8% |
