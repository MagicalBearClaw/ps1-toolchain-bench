/* Helpers for ps1bench tests. */
#pragma once

#include "common/hardware/pcsxhw.h"
#include "common/syscalls/syscalls.h"

#ifdef BENCH_DISC
#include "disc.h"

/* End the test on the hardware disc (MIC-40): back to the launcher. */
static inline __attribute__((noreturn)) void bench_exit(int code) {
    (*(void (*volatile *)(int))BENCH_DISC_RETURN)(code);
    __builtin_unreachable();
}
#else
/* End the test: PCSX-Redux (-testmode) exits with this code. */
static inline __attribute__((noreturn)) void bench_exit(int code) {
    pcsx_exit(code);
    for (;;) {
    }
}
#endif
