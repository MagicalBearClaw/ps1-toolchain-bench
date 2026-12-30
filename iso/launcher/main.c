/* The hardware disc's launcher (MIC-40).
 *
 * Runs each program on the disc in turn, as the BIOS would (Load, Exec),
 * captures what it prints, compares that and its exit code with what
 * bench run expects, and shows the results on the TV and the TTY. See
 * iso/README.md. */
#include <stdint.h>

#include "common/hardware/pcsxhw.h"
#include "common/syscalls/syscalls.h"
#include "hooks.h"
#include "manifest.h"
#include "screen.h"

NUGGET_BIOS_THUNK(syscall_load, 0xa0, 0x42)
NUGGET_BIOS_THUNK(syscall_exec, 0xa0, 0x43)

struct exec_header {
    uint32_t pc0, gp0, t_addr, t_size, d_addr, d_size, b_addr, b_size, s_addr, s_size;
    uint32_t sp, fp, gp, ret, base;
};

extern int __nugget_bios_syscall_load(const char *path, struct exec_header *header);
extern int __nugget_bios_syscall_exec(struct exec_header *header, int argc, char **argv);

struct disc_jmp {
    uint32_t regs[12];
};
int disc_setjmp(struct disc_jmp *j) __attribute__((returns_twice));

void pad_init(void);
int pad_x(void);

#define IMASK (*(volatile uint32_t *)0x1f801074)
#define DPCR (*(volatile uint32_t *)0x1f8010f0)
#define VECTOR ((volatile uint32_t *)0x80000080)

#define EXITED 0x10000

static char captured[8192];
static int captured_len;
static uint32_t bios_vector[4];
static char line[96];

/* The program's exit code, EXITED set; without it, why it never ran. */
static int run(const struct disc_entry *e) {
    static struct exec_header header;
    static struct disc_jmp jmp;
    uint32_t imask = IMASK, dpcr = DPCR;
    if (!__nugget_bios_syscall_load(e->path, &header)) return 1;
    syscall_flushCache();
    captured_len = 0;
    hooks_install(captured, sizeof captured, &captured_len);
    int r = disc_setjmp(&jmp);
    if (r == 0) {
        __nugget_bios_syscall_exec(&header, 0, 0);
        r = 2;
    }
    hooks_remove();
    /* What a test may have changed that the BIOS needs to read the CD. */
    enterCriticalSection();
    for (int i = 0; i < 4; i++) VECTOR[i] = bios_vector[i];
    syscall_flushCache();
    IMASK = imask;
    DPCR = dpcr;
    leaveCriticalSection();
    return r;
}

static int format(char *out, int cap, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = disc_vformat(out, cap - 1, fmt, ap);
    va_end(ap);
    out[n < cap - 1 ? n : cap - 1] = 0;
    return n;
}

/* Line n (from 1) of text, into out. */
static void nth_line(const char *text, int len, int n, char *out, int cap) {
    int i = 0;
    while (n > 1 && i < len)
        if (text[i++] == '\n') n--;
    int k = 0;
    while (i < len && text[i] != '\n' && k < cap - 1) out[k++] = text[i++];
    out[k] = 0;
}

static int same(const char *a, const char *b, int n) {
    while (n-- > 0)
        if (*a++ != *b++) return 0;
    return 1;
}

static int length(const char *s) {
    int n = 0;
    while (s[n]) n++;
    return n;
}

/* 0 if the output is the expected one, else the first line that differs. */
static int first_difference(const char *want) {
    int wlen = length(want), i = 0, n = 1;
    while (i < captured_len && i < wlen && captured[i] == want[i])
        if (captured[i++] == '\n') n++;
    return i == captured_len && i == wlen ? 0 : n;
}

/* The results page groups a test's variants on one line: "hilo gcc Os+ O2+ clang Os+ O2-". */
static char group[160];
static int group_len, group_failed;
static const char *group_test, *group_tc;
static int group_tc_len;

static void append(const char *s, int n) {
    while (n-- > 0 && group_len < (int)sizeof group - 1) group[group_len++] = *s++;
    group[group_len] = 0;
}

static void flush_group(void) {
    if (group_test) screen_add(0, group_failed ? RED : GREEN, group);
    group_test = 0;
}

static void add_variant(const struct disc_entry *e, int ok) {
    const char *name = e->test;
    for (const char *p = name; *p; p++)
        if (*p == '/') name = p + 1;
    if (group_test != e->test) {
        flush_group();
        group_test = e->test, group_tc = 0, group_len = 0, group_failed = 0;
        append(name, length(name));
    }
    const char *opt = e->variant;
    while (*opt && *opt != ' ') opt++;
    int tc_len = (int)(opt - e->variant);
    if (!group_tc || tc_len != group_tc_len || !same(group_tc, e->variant, tc_len)) {
        append(" ", 1);
        append(e->variant, tc_len);
        group_tc = e->variant, group_tc_len = tc_len;
    }
    if (*opt == ' ') opt++;
    if (*opt == '-') opt++;
    append(" ", 1);
    append(opt, length(opt));
    append(ok ? "+" : "-", 1);
    group_failed |= !ok;
}

static void bios_version(char *out, int cap) {
    /* The kernel's BCD date, and the version string of ROMs that have one. */
    uint32_t date = *(volatile uint32_t *)0xbfc00100;
    const volatile char *s = (const volatile char *)0xbfc7ff32;
    int n = format(out, cap, "%x", date);
    if (s[0] == 'S' && s[1] == 'y') {
        out[n++] = ' ';
        for (int i = 0; s[i] >= ' ' && s[i] < 127 && n < cap - 1; i++) out[n++] = s[i];
        out[n] = 0;
    }
}

int main(void) {
    for (int i = 0; i < 4; i++) bios_vector[i] = VECTOR[i];
    /* The BIOS starts the boot program in a critical section; reading the
     * CD needs interrupts. */
    leaveCriticalSection();
    screen_init();
    char version[64];
    bios_version(version, sizeof version);
    format(line, sizeof line, "ps1bench disc %s", __DATE__);
    ramsyscall_printf("%s BIOS %s\n", line, version);
    screen_add(0, WHITE, line);
    format(line, sizeof line, "BIOS %s", version);
    screen_add(0, WHITE, line);
    screen_add(1, WHITE, "hardware probes (psx-spx in brackets)");
    screen_show(0);

    int passed = 0, total = 0, canary_ok = 0;
    for (int i = 0; i < disc_count; i++) {
        const struct disc_entry *e = &disc_entries[i];
        format(line, sizeof line, "running %s %s", e->test, e->variant);
        ramsyscall_printf("%s\n", line);
        screen_status(line);
        int r = run(e);
        int diff = first_difference(e->expected);
        int code_ok = (r & EXITED) && (r & 0xffff) == (e->exit_code & 0xffff);
        if (e->kind == DISC_PROBE) {
            for (int n = 1, at = 0; at < captured_len; n++) {
                char text[SCREEN_COLS * 2];
                nth_line(captured, captured_len, n, text, sizeof text);
                ramsyscall_printf("probe: %s\n", text);
                screen_add(1, WHITE, text);
                while (at < captured_len && captured[at] != '\n') at++;
                at++;
            }
            continue;
        }
        if (e->kind == DISC_CANARY) {
            /* Its expected output is wrong on purpose: the check must see it. */
            canary_ok = diff != 0 && code_ok;
            ramsyscall_printf("canary %s\n", canary_ok ? "PASS" : "FAIL");
            flush_group();
            screen_add(0, canary_ok ? GREEN : RED,
                       canary_ok ? "canary: a wrong output shows as FAIL" : "canary FAIL");
            continue;
        }
        total++;
        int ok = !diff && code_ok;
        passed += ok;
        add_variant(e, ok);
        if (ok) {
            ramsyscall_printf("%s %s PASS\n", e->test, e->variant);
        } else if (!(r & EXITED)) {
            const char *why = r == 1 ? "load" : "returned";
            ramsyscall_printf("%s %s FAIL %s\n", e->test, e->variant, why);
            flush_group();
            format(line, sizeof line, "%s %s %s", e->test, e->variant, why);
            screen_add(0, RED, line);
        } else if (diff) {
            char got[SCREEN_COLS], want[SCREEN_COLS];
            nth_line(captured, captured_len, diff, got, sizeof got);
            nth_line(e->expected, length(e->expected), diff, want, sizeof want);
            ramsyscall_printf("%s %s FAIL line %d\n  got:  %s\n  want: %s\n", e->test,
                              e->variant, diff, got, want);
            flush_group();
            format(line, sizeof line, "%s %s line %d", e->test, e->variant, diff);
            screen_add(0, RED, line);
            format(line, sizeof line, " got  %s", got);
            screen_add(0, RED, line);
            format(line, sizeof line, " want %s", want);
            screen_add(0, RED, line);
        } else {
            ramsyscall_printf("%s %s FAIL exit %d\n", e->test, e->variant, r & 0xffff);
            flush_group();
            format(line, sizeof line, "%s %s exit %d", e->test, e->variant, r & 0xffff);
            screen_add(0, RED, line);
        }
    }
    flush_group();
    format(line, sizeof line, "%d/%d PASS", passed, total);
    ramsyscall_printf("%s\n", line);
    screen_init();
    screen_add(0, passed == total ? GREEN : RED, line);
    screen_status("X: hardware probes");
    screen_show(0);
    pcsx_exit(passed == total && canary_ok ? 0 : 1);

    pad_init();
    int page = 0, held = 0;
    for (;;) {
        int x = pad_x();
        if (x < 0) continue;
        if (x && !held) {
            page ^= 1;
            screen_show(page);
        }
        held = x;
    }
}
