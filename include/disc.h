/* The hardware disc's return vector (MIC-40).
 *
 * The disc's launcher lives at 0x801C0000 and keeps at that address a
 * pointer to a function that takes the test's exit code and never returns:
 * it goes back to the launcher. Disc builds of the tests (BENCH_DISC) end
 * through it instead of PCSX-Redux's exit port. */
#pragma once

#define BENCH_DISC_RETURN 0x801C0000u
