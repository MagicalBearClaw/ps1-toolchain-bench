# micro/ (tier 1)

Small C programs, each aimed at one thing. Most print one checksum, so GCC and clang must compute the same result. The `expected.txt` of the M5 benchmarks was checked against a native build of the same `main.c`, under UBSan, so it does not just repeat what GCC printed.

## Correctness

| Test | Checks |
|---|---|
| `hello` | crt0, `printf` and every output format (M2 gate) |
| `smoke-asm` | an assembly-only program with its own `_start` |
| `int-libcalls` | 64-bit and bit-counting libcalls against libgcc |
| `softfloat` | soft-float libcalls on edge cases, bit for bit against libgcc |
| `atomics` | compiler-rt's interrupt-masking atomics, including against an interrupt handler |
| `clear-cache` | `__clear_cache` calls BIOS FlushCache |

## M5 benchmarks

One per M5 optimization ticket. The metric to watch is in the report's Code table or in its cycles. Timings are from psx-spx's CPU page.

| Test | Ticket | What it exercises | Watch |
|---|---|---|---|
| `sched` | MIC-47 scheduling model | FIR filter, independent sums, a multiply used late | cycles |
| `load-delay` | MIC-48 load-delay recognizer | table lookups, pointer chasing, struct field sums | load NOPs |
| `delay-slots` | MIC-49 delay slot filling | a tokenizer, clamps, calls with argument setup | filled slots |
| `mult-div` | MIC-50 mult/div latency | FNV-1a, quotient and remainder loops, 16.16 fixed point. mult takes 6, 9 or 13 cycles by the size of rs; div takes 36 | cycles, HI/LO NOPs |
| `small-data` | MIC-51 `$gp` small data | a game step over many small globals | text, cycles |
| `size-addressing` | MIC-52 `-Os` size | global struct fields, constants, array elements, callee-saved registers | text at `-Os` |
| `float-ops` | MIC-53, MIC-54 soft-float | float and double arithmetic, compares, conversions | the runtime table |
| `unaligned` | MIC-55 unaligned access | packed records, little-endian fields at odd offsets | load NOPs, cycles |
| `small-copies` | MIC-56 small memcpy/memset | struct copies, small `__builtin_memcpy`/`memset`. `memcpy` and `memset` are byte loops in `mem.s` | text, cycles |
| `tail-calls` | MIC-57 tail calls, leaf frames | wrappers ending in a call, leaf functions | frames |
| `section-gc` | MIC-58 section GC | mostly unused code and data | text, data |

`float-ops` builds all four variants. The report's runtime table compares compiler-rt (gcc-rt) and Zig's `compiler_rt` (gcc-zig) with libgcc, on the same GCC objects.
