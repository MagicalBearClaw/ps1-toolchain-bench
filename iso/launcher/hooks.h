/* Capturing what a test prints (MIC-40). Programs reach the BIOS through
 * the jump tables in RAM (A at 0x200, B at 0x874), so replacing the entries
 * of A(3Ch) putchar, A(3Fh) printf and B(3Dh) putchar captures it all. */
#pragma once

#include <stdarg.h>

void hooks_install(char *buf, int cap, int *len);
void hooks_remove(void);
int disc_vformat(char *out, int cap, const char *fmt, va_list ap);
