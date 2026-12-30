/* The pad, through the BIOS (MIC-40): X switches between the two pages. */
#include <stdint.h>

#include "common/syscalls/syscalls.h"

NUGGET_BIOS_THUNK(syscall_changeClearPad, 0xb0, 0x5b)
extern void __nugget_bios_syscall_changeClearPad(int value);

static uint8_t pad1[34], pad2[34];

void pad_init(void) {
    syscall_initPad(pad1, sizeof pad1, pad2, sizeof pad2);
    syscall_startPad();
    /* 1: the pad handler acknowledges the VBlank interrupt. Nothing else
     * here does, and with 0 the interrupt would fire again at once, for
     * ever, and starve the program. */
    __nugget_bios_syscall_changeClearPad(1);
}

/* 1 if X is held on the first pad, 0 if not, -1 if the buffer holds no
 * answer from a pad: status not 0, or byte 1, the pad's ID (0x41 digital,
 * 0x73 analog, 0x53...), without 4, 5 or 7 in its top nibble. Before the
 * first answer the buffer is zeros, which would read as every button held. */
int pad_x(void) {
    unsigned type = pad1[1] >> 4;
    if (pad1[0] != 0 || (type != 4 && type != 5 && type != 7)) return -1;
    return !(pad1[3] & 0x40);
}
