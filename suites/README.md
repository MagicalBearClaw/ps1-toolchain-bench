# suites/ (tier 2)

Standard benchmark suites, built unmodified with both compilers. Each directory holds only a port: the sources stay in `third_party/`, pinned.

| Test | Source | Checks itself by | Run |
|---|---|---|---|
| `coremark` | CoreMark 1.0, `third_party/coremark` (git submodule, v1.02, Apache 2.0 with EEMBC's terms in its `LICENSE.md`) | its list, matrix and state CRCs: `core_portme.c` exits 1 unless CoreMark compared them and all matched | 2K performance run, 10 iterations |
| `dhrystone` | Dhrystone 2.1, `third_party/dhrystone` (netlib, see its README) | `port.c` exits with the number of final values that differ from Dhrystone's "should be" | 10,000 runs |

Both `expected.txt` files are the output of a native build of the same sources, run under UBSan, so they do not just repeat what GCC printed.

## Timing

The harness's cycle count is the result. Each benchmark also times itself, as it is written to, with root counter 1 counting hblanks (`include/bench_timer.h`). The runs are kept well under a second, so the emulator runs are quick. That is also too short for either benchmark to report a score:

- CoreMark prints `ERROR! Must execute for at least 10 secs` and `Errors detected`. Those lines are in `expected.txt`: its CRC verdict is checked separately.
- Dhrystone prints `Measured time too small`. Its rate would need `%f`, which the BIOS `printf` does not have.

## Porting notes

- CoreMark: `core_portme.h` sets the configuration (no float, static memory, volatile seeds) and sends `ee_printf` to the BIOS `printf`.
- Dhrystone is 1988 C. It is built with `-std=gnu89` (implicit `int`, `char *malloc()`). `port/stdio.h` stands in for the header it includes. `port.c` supplies `scanf` (the number of runs), plain C `strcpy` and `strcmp` (both compilers build them, since they are in the timed loop), `malloc` and `time`. `-Dmain=dhry_main` lets `port.c` call Dhrystone's `main` and check the result, because returning from `main` does not end a PS1 program.
