# iso/ (the hardware disc, MIC-40)

`python -I bench.py iso` builds a CD image that runs the hazard tier,
`zig/hello` and the GTE suite (`examples/psyqo-gte`, `zig/gte`) on a real PS1, with the results on the TV. See
`docs/hardware-runs.md` for the run itself.

| Directory | What it is |
|---|---|
| `launcher/` | The disc's boot program. Built with GCC at -O2, at 0x801C0000, above every test. |
| `canary/` | Prints `canary`; the manifest expects `canary?`. The launcher must call it a mismatch, which shows that a wrong output is reported. |
| `probe/` | Readings for hazard rows that only the console can answer (H4, H7, H14), with psx-spx's answer in brackets. Not checked. |

## How the launcher runs a test

1. It loads the test's PS-X EXE from the CD with the BIOS (`Load`, A(42h)).
2. It replaces the BIOS's A(3Ch) putchar, A(3Fh) printf and B(3Dh)
   putchar in the RAM jump tables (A at 0x200, B at 0x874), so what the
   test prints goes to a buffer. Its own printf (`launcher/printf.c`)
   formats the test's printf calls; `bench iso` refuses a test that uses a
   conversion it lacks.
3. It saves its registers (`run.s`, `disc_setjmp`) and starts the test
   (`Exec`, A(43h)).
4. Disc builds of the tests are the bench's own, compiled with
   `BENCH_DISC`: `bench_exit` then calls the function whose address is the
   word at 0x801C0000 (`include/disc.h`), `disc_return`, which returns to
   the launcher with the exit code.
5. The launcher puts back the BIOS tables, the exception vector, the
   interrupt mask and the DMA control register, then compares the output
   and exit code with the manifest that `bench iso` generated from the
   tests' `expected.txt` and `exit_code`.

The screen is 320x240 in the video mode the BIOS chose. Page 1 has a line
per test, `+` or `-` per variant, and the first differing line of a
failure; X on the pad shows page 2, the probes. The TTY gets the same
results, which `bench iso` reads when it boots the image in PCSX-Redux.
