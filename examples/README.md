# examples/ (tier 3)

Library code from nugget and PSn00bSDK, unmodified, built with both compilers. Their own demos loop forever, drawing frames or playing audio, so each test here has its own `main.c`. It drives the library through a fixed amount of work on real assets, as fast as the CPU allows (no waiting for vsync or timers), checks the result, and exits with the number of wrong values.

The expected values do not come from GCC's output. Each was worked out independently:

| Test | Library | Work | Checked against |
|---|---|---|---|
| `nugget-lz4` | nugget `lz4`, `crc32` | decompress two assets, CRC them both ways | zlib's CRC-32 of the originals; `make_lz4.py` made the blocks, checked by a native build of the same `lz4.c` |
| `nugget-modplayer` | nugget `modplayer` | play the demo module once (3835 polls) | the module's header and patterns: it only uses speed 6, so the poll count, pattern order and key-ons per channel follow |
| `nugget-psmplayer` | nugget `psmplayer` | play the demo song's first 4000 events | `test.psm` and the PSM spec's timing: the poll the last event fires on, and its NOTE_ONs |
| `nugget-gpdplayer` | nugget `gpdplayer` | play the GPUDUMP test stream | `mktest.py`: 60 frames, GPU version 2, and the uploaded pattern read back from VRAM |
| `psn00b-lzp` | PSn00bSDK `lzp`, libc `malloc` and `string` | compress and decompress two assets | sizes from a native build of the same `lzp`; zlib's CRC-32 |
| `psn00b-gte` | PSn00bSDK `psxgte` (C, asm, inline GTE macros) | 32 rotations: `RotMatrix`, `MulMatrix`, `ApplyMatrixLV`, RTPS of a cube | `host_model.c`: the same computation on a native model of the GTE written from psx-spx |

PSn00bSDK is pinned at v0.24 (`third_party/psn00bsdk`, MPL 2.0).

## What bringing them up found in the LLVM fork

- **MIC-148:** the delay slot filler made a load-delay hazard in nugget's MOD player (`MOD_Poll` never got past row 1).
- **MIC-149:** the integrated assembler grouped macro arguments in parentheses, so PSn00bSDK's GTE macros did not assemble. gas splits at every comma.
- **MIC-150:** clang rejected `"$t0"` as a clobber; GCC accepts it.

PSn00bSDK v0.24's `gte_SetRotMatrix` and `gte_SetTransMatrix` write `$t0` and `$t1` without listing them as clobbered. `psn00b-gte` sets the GTE matrix with its own asm instead, so that bug cannot make the compilers differ.
