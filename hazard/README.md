# hazard/ (tier 4)

Hazard torture tests: programs whose output is wrong when a load-delay,
HI/LO, coprocessor or branch-delay hazard is mishandled, or when the CPU
does something other than psx-spx says. The rows H1 to H17 are those of
`docs/ps1/hazards.md` in the LLVM fork (MIC-10).

Each test prints its results, and `expected.txt` is what the hardware does
according to psx-spx. Results from compiled C were checked against a native
build. GCC and clang builds must both match it, except where noted. Every
test also builds a PS-EXE, for the disc image of the hardware run (MIC-40).

Hand-written code is in `.s` files. In `.set noreorder` it is written
exactly as it runs, so it tests the CPU. In `.set reorder` it leaves the
padding to the assembler (gas for GCC builds, LLVM's for clang builds), so it
tests the assembler. Some `noreorder` code breaks hazard rules on purpose:
`bench hazards` reports these ELFs. The scan in `bench run` (MIC-152) still
checks this tier: each test names its deliberate functions in `hazard_allow`,
so the compiled code next to them must pass.

## Tests

| Test | Rows | Checks |
|---|---|---|
| `noreorder-old-value` | H1, H9 | `lw; addu` in `noreorder` reads the old value in the load delay slot; in `reorder` the pair is padded and reads the new one (MIC-21). |
| `load-delay` | H1, H2, H3, H9 | Old value after `lb lbu lh lhu lw` in `noreorder`, and after a load in the delay slot of a branch (read at the target), of `jal` (read by the callee) and of `jr $ra` (read by the caller). `lwr` in the delay slot of `lw` to the same register merges with the value in flight; `lwl; lwr` with no `nop` between merge. The same loads in `reorder` read the new value. Compiled loads feeding branches, calls, returns, a switch and a list walk. |
| `hilo` | H4 | `mflo; mult`, `mfhi; div`, `mflo; mtlo`, `mfhi; mthi` and `mflo` before a label in `reorder`: the assembler keeps two instructions between them. Compiled multiply, divide and 64-bit multiply chains whose HI/LO reads feed the next one. |
| `cop` | H5, H6, H7, H8 | Old value after `mfc0` and `mfc2` in `noreorder`; `mfc0` padded in `reorder`. `rfe` pops the KU/IE stack. With SR.CU2 off, `mfc2` raises Coprocessor Unusable (CE 2). Turning CU2 on and using the GTE at once works. |
| `gte` | H5 | GTE write latency in `reorder`: `mtc2` then `mfc2`, IRGB then IR1–IR3, LZCS then LZCR, SXY0–2 then NCLIP. clang only (below). |
| `exceptions` | H11, H12, H13 | Misaligned `lw lh lhu` raise AdEL and `sw sh` AdES, with BadVaddr; byte accesses and `lwl/lwr` don't fault. `div`/`divu` by zero and `div` INT_MIN/-1 results. The compiler's divide-by-zero check reaches `break 7`. `add` overflow raises Ov, `addu` doesn't. `break` raises Bp. |
| `div-checks`, `div-checks-off`, `div-checks-psyq` | H12, H13 | Compiled `/` and `%` (signed and unsigned) by zero, INT_MIN/-1 and ordinary values, from one `main.c` built three ways. With the default check, each divide by zero reaches `break 7` and then reads the hardware's LO/HI. With `-mno-check-zero-division` nothing traps and the results are psx-spx's. With clang's `-mpsyq-div-check` (MIC-22), INT_MIN/-1 also reaches `break 6`; that build is clang only, since GCC has no such option. |
| `mmio-dma` | H14, H15 | A byte store to the exit port does nothing. DMA channel 6 (OTC) fills a buffer the CPU stored to just before, with compiler barriers on both sides; the CPU then reads what the DMA wrote. |

`common/` has the exception catcher that `cop` and `exceptions` use
(`exc.h`). It points the vector at 0x80000080 to its own handler with
interrupts masked, records Cause, BadVaddr and EPC, and skips the faulting
instruction.

Covered elsewhere:

* H16 (instruction cache after loading code): `micro/clear-cache`.
  PCSX-Redux models the cache, and without the flush the test runs stale
  code.
* H17 (atomics without LL/SC): `micro/atomics` and `zig/atomics`.

## GCC and gas

`gte` is built with clang only. gas pads `mtc2` before a read of the same
register or a GTE command with one `nop`. psx-spx says the GTE needs two
instructions (three after IRGB), and PCSX-Redux models this. GCC builds of
`gte` read the value from before each write: every line is one step
behind. LLVM's assembler pads by the GTE rule on r3000a (MIC-44). GCC never
emits COP2 instructions, and code built with gas spaces GTE writes by hand,
as psyqo's `Safe` accessors do.

## Manual-only

These can't be checked deterministically, or PCSX-Redux doesn't model them.
They need the hardware run (MIC-40). The disc's probe page (`iso/probe`)
gives readings for H4, H7 and H14; `docs/hardware-runs.md` records them.

* H10, an interrupt between a load and the next instruction. The load
  completes during the handler, so the next instruction sees the new value.
  That depends on interrupt timing. Compiled code never reads a register in
  its load delay slot, so it can't depend on it.
* H4, unpadded `mflo; mult` in `noreorder`. The read is corrupted; how is
  not defined.
* H7, the COP2 enable latency. psx-spx says COP2 is enabled about two cycles
  after the `mtc0`. PCSX-Redux enables it at once, so `cop` passes there
  whatever the padding. On hardware it checks the assembler's padding.
* H5, the exact GTE counts psx-spx doesn't give. `mtc2` before another
  `mtc2`, LZCS to LZCR, and IR1–IR3 to ORGB are assumed to be two
  instructions.
* H14, the upper GPR bits that 8- and 16-bit stores put on the bus (MIC-24).
