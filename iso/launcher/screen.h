/* Text on the TV (MIC-40): two pages of 8x8 characters, drawn with the CPU
 * and copied to VRAM by DMA, one character row at a time.
 *
 * The text keeps to the title-safe part of the 320x240 picture, which a
 * CRT does not crop: rows 2 to 27 and columns 1 to 38 of the 40x30 grid.
 * Page 0 keeps its last three rows for the summary and two status lines. */
#pragma once

#include <stdint.h>

#define SCREEN_COLS 38
#define SCREEN_ROWS 26

#define WHITE 0x7fff
#define GREEN 0x03e0
#define RED 0x001f
#define YELLOW 0x03ff

void screen_init(void);
/* Add a line to a page, wrapped at SCREEN_COLS. Once the page is full the
 * last row counts the lines that did not fit. */
void screen_add(int page, uint16_t color, const char *text);
/* Page 0's summary row, under the results. */
void screen_summary(uint16_t color, const char *text);
/* Page 0's two status rows, at the bottom. */
void screen_status(const char *first, const char *second);
void screen_show(int page);
