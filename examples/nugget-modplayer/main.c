/* nugget's MOD player (third_party/nugget/modplayer, unmodified) playing its
 * demo module once through, as fast as it can be polled.
 *
 * nugget's demo polls from a timer and draws VU meters; here MOD_Poll is
 * called back to back, which is the player's whole cost. The module only sets
 * speed 6 (F06), the default, so the expected values follow from its header
 * and pattern data (test.toml):
 * - the song wraps to order 0 on poll 1 + 6 * 639 = 3835: MOD_Load leaves the
 *   tick at 6, so poll 1 plays row 0, and 10 orders hold 640 rows;
 * - the patterns play in the order table's sequence;
 * - each channel is keyed on once for each note in its column.
 * The exit code is the number of these that fail.
 */
#include <stdint.h>

#include "bench.h"
#include "modplayer/modplayer.h"

extern const struct MODFileFormat timewarped_hit;

static const uint8_t order_table[] = {1, 0, 2, 3, 1, 0, 2, 3, 4, 5};
static const unsigned notes[] = {633, 640, 512, 74};

int main(void) {
    int wrong = 0;
    MOD_Load(&timewarped_hit);
    ramsyscall_printf("%u channels, %u orders\n", MOD_Channels, MOD_SongLength);
    wrong += MOD_Channels != 4 || MOD_SongLength != sizeof(order_table);

    unsigned keyOns[4] = {0}, last[4] = {0};
    unsigned polls = 0, rows = 0, row = MOD_CurrentRow, order = MOD_CurrentOrder;
    uint8_t played[sizeof(order_table)];
    played[0] = MOD_CurrentPattern;
    /* Until the song wraps to order 0, or far past when it should. */
    while (polls < 10000) {
        MOD_Poll();
        polls++;
        for (unsigned ch = 0; ch < 4; ch++) {
            unsigned k = MOD_GetChannelKeyOns(ch);
            keyOns[ch] += (k - last[ch]) & 0xff;
            last[ch] = k;
        }
        if (MOD_CurrentRow != row) {
            row = MOD_CurrentRow;
            rows++;
        }
        if (MOD_CurrentOrder != order) {
            order = MOD_CurrentOrder;
            if (order == 0) break;
            played[order] = MOD_CurrentPattern;
        }
    }

    ramsyscall_printf("wrapped after %u polls, %u rows\n", polls, rows);
    wrong += polls != 3835;
    ramsyscall_printf("patterns:");
    for (unsigned i = 0; i < sizeof(order_table); i++) {
        ramsyscall_printf(" %u", played[i]);
        wrong += played[i] != order_table[i];
    }
    ramsyscall_printf("\nkey ons:");
    for (unsigned ch = 0; ch < 4; ch++) {
        ramsyscall_printf(" %u", keyOns[ch]);
        wrong += keyOns[ch] != notes[ch];
    }
    ramsyscall_printf("\n");
    bench_exit(wrong);
}
