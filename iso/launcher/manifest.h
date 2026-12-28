/* The programs on the disc, written by ps1bench/disc.py (manifest_c). */
#pragma once

enum { DISC_TEST, DISC_CANARY, DISC_PROBE };

struct disc_entry {
    const char *test;     /* "hazard/hilo" */
    const char *variant;  /* "gcc -O2" */
    const char *path;     /* "cdrom:\\T000.EXE;1" */
    const char *expected; /* what bench run expects it to print */
    int exit_code;
    int kind;
};

extern const struct disc_entry disc_entries[];
extern const int disc_count;
