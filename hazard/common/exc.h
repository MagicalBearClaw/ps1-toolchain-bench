/* Exception catcher for the hazard tests (MIC-25).
 *
 * hz_install() masks interrupts and points the general exception vector at
 * 0x80000080 to hz_handler (handler.s). The handler records the exception
 * and returns to the instruction after the one that raised it, so a test can
 * run an instruction that faults and print what happened. hz_remove() puts
 * the BIOS vector and the interrupt mask back.
 *
 * The faulting instruction must not be in a branch delay slot: the handler
 * skips one instruction and does not look at Cause.BD. No BIOS call may run
 * between the two, since the BIOS needs its own handler. */
#pragma once

#include <stdint.h>

struct hz_exc {
    uint32_t count;    /* exceptions taken since hz_install() or hz_clear() */
    uint32_t cause;    /* COP0 Cause of the last one */
    uint32_t badvaddr; /* COP0 BadVaddr of the last one */
    uint32_t epc;      /* COP0 EPC of the last one */
};

extern volatile struct hz_exc hz_exc;

void hz_install(void);
void hz_remove(void);
void hz_clear(void);

/* Cause.ExcCode of the last exception: 4 AdEL, 5 AdES, 9 Bp, 11 CpU, 12 Ov. */
static inline uint32_t hz_code(void) { return (hz_exc.cause >> 2) & 31; }
