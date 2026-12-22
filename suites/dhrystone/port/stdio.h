/* The <stdio.h> Dhrystone includes, for the PS1: printf is the BIOS's. The
 * rest of what it uses (scanf, strcpy, strcmp, malloc, time) is in port.c,
 * declared by dhry_1.c itself or left implicit, as in 1988. */
#ifndef DHRYSTONE_PORT_STDIO_H
#define DHRYSTONE_PORT_STDIO_H

#include "common/syscalls/syscalls.h"

#define printf ramsyscall_printf

#endif
