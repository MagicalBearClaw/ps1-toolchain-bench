/* Text on the TV (MIC-40): two pages of 40x30 characters, 8x8 each, drawn
 * with the CPU and copied to VRAM by DMA, one character row at a time. */
#pragma once

#include <stdint.h>

#define SCREEN_COLS 40
#define SCREEN_ROWS 30

#define WHITE 0x7fff
#define GREEN 0x03e0
#define RED 0x001f
#define YELLOW 0x03ff

void screen_init(void);
/* Add a line to a page, wrapped at SCREEN_COLS; returns its first row. */
int screen_add(int page, uint16_t color, const char *text);
/* Set the last row of page 0: what is running now. */
void screen_status(const char *text);
void screen_show(int page);
