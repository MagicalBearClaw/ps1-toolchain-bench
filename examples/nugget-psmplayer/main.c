/* nugget's PSM player (third_party/nugget/psmplayer, unmodified) playing the
 * first 4000 events of its demo song, as fast as it can be polled.
 *
 * nugget's demo polls from the hblank timer; here PSM_Poll is called back to
 * back. The song loops forever and lasts 175 seconds, so only its first 4000
 * events are played. The expected values come from the song file and the PSM
 * spec (test.toml):
 * - tick t is poll t + 1, and event i fires on tick deltaTick[0] + ... +
 *   deltaTick[i], so the 4000th event fires on poll 27605, together with the
 *   next 5, whose delta is 0: 4005 events;
 * - 2919 of those are NOTE_ONs, and with every channel in PSM_noteMirrorMask
 *   each one is queued as a notification.
 * The exit code is the number of values that are wrong.
 */
#include <stdint.h>

#include "bench.h"
#include "psmplayer/psmplayer.h"

extern const uint8_t test_vab[], test_vab_end[];
extern const uint8_t test_psm[], test_psm_end[];

#define EVENTS 4000

int main(void) {
    int wrong = 0;
    unsigned programs = PSM_LoadBank(test_vab, test_vab_end - test_vab);
    uint32_t events = PSM_LoadSong(test_psm, test_psm_end - test_psm);
    ramsyscall_printf("%u programs, %u events\n", programs, (unsigned)events);
    wrong += programs != 7 || events != 17099; /* the VAB and PSM headers */

    PSM_noteMirrorMask = 0xffff;
    unsigned polls = 0, notes = 0;
    struct PSM_Notify n;
    while (PSM_playing && PSM_currentEvent < EVENTS && polls < 100000) {
        PSM_Poll();
        polls++;
        while (PSM_PopNotify(&n)) notes += n.kind == PSM_NOTIFY_NOTE;
    }
    ramsyscall_printf("event %u on poll %u, %u notes, %u dropped\n", (unsigned)PSM_currentEvent,
                      polls, notes, (unsigned)PSM_notifyDropped);
    wrong += PSM_currentEvent != 4005;
    wrong += polls != 27605;
    wrong += notes != 2919;
    wrong += PSM_notifyDropped != 0;
    PSM_Silence();
    bench_exit(wrong);
}
