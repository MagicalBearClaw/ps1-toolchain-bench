#include "hooks.h"

#include <stdint.h>

#define A_TABLE ((volatile uint32_t *)0x80000200)
#define B_TABLE ((volatile uint32_t *)0x80000874)

static char *buf;
static int cap, *len;
static uint32_t saved_a3c, saved_a3f, saved_b3d;

static int hook_putchar(int c) {
    if (*len < cap) buf[*len] = (char)c;
    if (*len < cap) ++*len;
    return c;
}

static int hook_printf(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = disc_vformat(buf + *len, cap - *len, fmt, ap);
    va_end(ap);
    *len += n < cap - *len ? n : cap - *len;
    return n;
}

void hooks_install(char *b, int c, int *l) {
    buf = b, cap = c, len = l;
    saved_a3c = A_TABLE[0x3c], saved_a3f = A_TABLE[0x3f], saved_b3d = B_TABLE[0x3d];
    A_TABLE[0x3c] = (uint32_t)hook_putchar;
    A_TABLE[0x3f] = (uint32_t)hook_printf;
    B_TABLE[0x3d] = (uint32_t)hook_putchar;
}

void hooks_remove(void) {
    A_TABLE[0x3c] = saved_a3c;
    A_TABLE[0x3f] = saved_a3f;
    B_TABLE[0x3d] = saved_b3d;
}
