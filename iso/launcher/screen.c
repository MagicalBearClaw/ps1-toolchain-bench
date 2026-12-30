#include "screen.h"

#include "font8x8_basic.h"

#define GPU_DATA (*(volatile uint32_t *)0x1f801810)
#define GPU_STAT (*(volatile uint32_t *)0x1f801814)
#define DMA2_MADR (*(volatile uint32_t *)0x1f8010a0)
#define DMA2_BCR (*(volatile uint32_t *)0x1f8010a4)
#define DMA2_CHCR (*(volatile uint32_t *)0x1f8010a8)
#define DPCR (*(volatile uint32_t *)0x1f8010f0)

struct row {
    char text[SCREEN_COLS];
    uint16_t color;
};

static struct row pages[2][SCREEN_ROWS];
static int used[2];
static int shown;
static uint16_t pixels[8][320];

static void gp0(uint32_t v) {
    while (!(GPU_STAT & (1u << 26))) {
    }
    GPU_DATA = v;
}

static void gp1(uint32_t v) { GPU_STAT = v; }

void screen_init(void) {
    /* The BIOS left the console's own video mode: keep it. */
    int pal = (GPU_STAT >> 20) & 1;
    int y1 = pal ? 0x3b : 0x10;
    gp1(0x00000000);
    gp1(0x08000001 | (pal << 3));
    gp1(0x05000000);
    gp1(0x06000000 | 0x260 | ((0x260 + 320 * 8) << 12));
    gp1(0x07000000 | y1 | ((y1 + 240) << 10));
    gp0(0xe1000400);
    gp0(0xe3000000);
    gp0(0xe4000000 | (239 << 10) | 319);
    gp0(0xe5000000);
    gp1(0x03000000);
}

/* Where the text grid sits in the 40x30 grid of the picture. */
#define FIRST_ROW 2
#define FIRST_COL 1

static void draw_row(int page, int row) {
    const struct row *r = &pages[page][row];
    for (int y = 0; y < 8; y++) {
        for (int x = 0; x < 320; x++) pixels[y][x] = 0;
        for (int col = 0; col < SCREEN_COLS; col++) {
            unsigned char c = (unsigned char)r->text[col];
            unsigned bits = c < 128 ? (unsigned char)font8x8_basic[c][y] : 0;
            uint16_t *out = &pixels[y][(FIRST_COL + col) * 8];
            for (int x = 0; x < 8; x++) out[x] = (bits >> x) & 1 ? r->color : 0;
        }
    }
    gp0(0x01000000);
    /* GPUSTAT bit 26 drops once a command word is in: its parameters go
     * straight after it. */
    gp0(0xa0000000);
    GPU_DATA = (uint32_t)((FIRST_ROW + row) * 8) << 16;
    GPU_DATA = (8u << 16) | 320;
    gp1(0x04000002);
    DPCR |= 0x800;
    DMA2_MADR = (uint32_t)pixels;
    DMA2_BCR = 16 | ((320 * 8 / 2 / 16) << 16);
    DMA2_CHCR = 0x01000201;
    while (DMA2_CHCR & 0x01000000) {
    }
}

static void set_row(int page, int row, uint16_t color, const char *text, int indent) {
    struct row *r = &pages[page][row];
    int i = 0;
    for (; i < indent; i++) r->text[i] = ' ';
    while (i < SCREEN_COLS && *text) r->text[i++] = *text++;
    for (; i < SCREEN_COLS; i++) r->text[i] = ' ';
    r->color = color;
    if (shown == page) draw_row(page, row);
}

/* Page 0: results, then the summary row and two status rows. */
#define SUMMARY_ROW (SCREEN_ROWS - 3)
static int content_rows(int page) { return page == 0 ? SUMMARY_ROW : SCREEN_ROWS; }

static int dropped[2];

static void more(int page) {
    char text[SCREEN_COLS + 1] = "+";
    int n = dropped[page], len = 1;
    char digits[8];
    int k = 0;
    do digits[k++] = '0' + n % 10;
    while (n /= 10);
    while (k) text[len++] = digits[--k];
    const char *tail = " more lines";
    while (*tail) text[len++] = *tail++;
    text[len] = 0;
    set_row(page, content_rows(page) - 1, YELLOW, text, 0);
}

void screen_add(int page, uint16_t color, const char *text) {
    int indent = 0;
    do {
        int n = 0;
        while (text[n] && n < SCREEN_COLS - indent) n++;
        if (used[page] < content_rows(page)) {
            char piece[SCREEN_COLS + 1];
            for (int i = 0; i < n; i++) piece[i] = text[i];
            piece[n] = 0;
            set_row(page, used[page]++, color, piece, indent);
        } else {
            /* Full: the last row gives way to a count of the rows that are
             * missing, itself included. */
            dropped[page] += dropped[page] ? 1 : 2;
            more(page);
        }
        text += n;
        indent = 2;
    } while (*text);
}

void screen_summary(uint16_t color, const char *text) { set_row(0, SUMMARY_ROW, color, text, 0); }

void screen_status(const char *first, const char *second) {
    set_row(0, SCREEN_ROWS - 2, YELLOW, first, 0);
    set_row(0, SCREEN_ROWS - 1, YELLOW, second, 0);
}

void screen_show(int page) {
    shown = page;
    gp0(0x02000000);
    GPU_DATA = 0;
    GPU_DATA = (240u << 16) | 320;
    for (int row = 0; row < SCREEN_ROWS; row++) draw_row(page, row);
}
