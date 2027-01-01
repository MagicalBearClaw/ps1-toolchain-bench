# Hardware runs

The test disc (`python -I bench.py iso`, MIC-40) on a real PS1. PCSX-Redux
passes the same disc before every run; this file records what the console
does. A difference between the two becomes its own ticket.

## Checklist

1. `python -I bench.py iso`. It must end with `PASS  N/N in PCSX-Redux,
   canary PASS`. The emulator boots the BIOS in `tools.toml`, which is
   PCSX-Redux's OpenBIOS, not Sony's; `--bios` takes a dump of the
   console's own BIOS instead. If the console stops at the Sony logo, set
   `[mkpsxiso] license` to the Psy-Q licence file for its region
   (`tools.example.toml`) and build again.
2. Burn `build/iso/image/ps1bench.cue` (with its `.bin`) to a CD-R as
   Mode 2/2352, disc-at-once, at the slowest speed the burner offers. Older
   drives read slow burns best.
3. Boot it on the console. The bottom two lines show `running n/N` and
   the test and variant while each program runs: if the console hangs,
   they name the program.
4. When the bottom lines say `done` and `X: hardware probes`, photograph
   page 1. Each
   test has one line, with `+` or `-` for each variant; a failure adds the
   first wrong line, `got` and `want`. The second line is the BIOS (its
   date and, on later models, its version string). The canary line must
   say `canary: a wrong output shows as FAIL`.
5. Press X and photograph page 2, the probes. Each reading has psx-spx's
   answer in brackets.
6. Note the console model from the label underneath (SCPH-xxxx) and its
   region.

## Runs

| Date | Console | BIOS | Result | Probes | Notes |
|---|---|---|---|---|---|
| pending | | | | | First run waits for CD-Rs (MIC-40). The disc now also has the GTE suite (MIC-45): `examples/psyqo-gte` (GCC and clang) and `zig/gte`. |
