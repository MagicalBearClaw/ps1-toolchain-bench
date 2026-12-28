/* The launcher's printf, for the tests' BIOS printf calls (MIC-40).
 * Conversions: %d %u %x %c %s %%, with a width, '0' padding and '-'.
 * ps1bench/disc.py (PRINTF_CONVERSIONS) refuses tests that use others. */
#include <stdarg.h>
#include <stdint.h>

#include "hooks.h"

struct out {
    char *p;
    int n, cap;
};

static void put(struct out *o, char c) {
    if (o->n < o->cap) o->p[o->n] = c;
    o->n++;
}

static void field(struct out *o, const char *s, int len, int width, int left, char pad) {
    if (!left)
        for (int i = len; i < width; i++) put(o, pad);
    for (int i = 0; i < len; i++) put(o, s[i]);
    if (left)
        for (int i = len; i < width; i++) put(o, ' ');
}

int disc_vformat(char *out, int cap, const char *fmt, va_list ap) {
    struct out o = {out, 0, cap};
    char digits[12];
    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            put(&o, *fmt);
            continue;
        }
        fmt++;
        int left = 0, width = 0;
        char pad = ' ';
        if (*fmt == '-') left = 1, fmt++;
        if (*fmt == '0') pad = '0', fmt++;
        while (*fmt >= '0' && *fmt <= '9') width = width * 10 + (*fmt++ - '0');
        if (left) pad = ' ';
        int len = 0, neg = 0;
        uint32_t v;
        switch (*fmt) {
            case 'd': {
                int32_t s = va_arg(ap, int32_t);
                neg = s < 0;
                v = neg ? -(uint32_t)s : (uint32_t)s;
                goto decimal;
            }
            case 'u':
                v = va_arg(ap, uint32_t);
            decimal:
                do digits[sizeof digits - 1 - len++] = '0' + v % 10;
                while (v /= 10);
                if (neg) {
                    if (pad == '0') {
                        put(&o, '-');
                        width--;
                    } else {
                        digits[sizeof digits - 1 - len++] = '-';
                    }
                }
                field(&o, digits + sizeof digits - len, len, width, left, pad);
                break;
            case 'x':
                v = va_arg(ap, uint32_t);
                do digits[sizeof digits - 1 - len++] = "0123456789abcdef"[v & 15];
                while (v >>= 4);
                field(&o, digits + sizeof digits - len, len, width, left, pad);
                break;
            case 'c':
                digits[0] = (char)va_arg(ap, int);
                field(&o, digits, 1, width, left, ' ');
                break;
            case 's': {
                const char *s = va_arg(ap, const char *);
                while (s[len]) len++;
                field(&o, s, len, width, left, ' ');
                break;
            }
            case '%':
                put(&o, '%');
                break;
            default:
                return o.n;
        }
    }
    return o.n;
}

/* GCC turns loops into these at -O2, and the launcher has no libc. */
void *memset(void *d, int c, unsigned n) {
    unsigned char *p = d;
    while (n--) *p++ = (unsigned char)c;
    return d;
}

void *memcpy(void *d, const void *s, unsigned n) {
    unsigned char *p = d;
    const unsigned char *q = s;
    while (n--) *p++ = *q++;
    return d;
}
