/* The pad, through the BIOS (MIC-40): X switches between the two pages. */
#include <stdint.h>

#include "common/syscalls/syscalls.h"

NUGGET_BIOS_THUNK(syscall_changeClearPad, 0xb0, 0x5b)
extern void __nugget_bios_syscall_changeClearPad(int value);

static uint8_t pad1[34], pad2[34];

void pad_init(void) {
    syscall_initPad(pad1, sizeof pad1, pad2, sizeof pad2);
    syscall_startPad();
    __nugget_bios_syscall_changeClearPad(0);
}

/* Whether X is held on the first pad. */
int pad_x(void) { return pad1[0] == 0 && !(pad1[3] & 0x40); }
