/* MIC-51 ($gp-relative small data): many accesses to small global variables.
 * At nugget's default -G0, each access to a global needs a lui for its high
 * half; with -G8 and $gp, a small object is one lw/sw away. The globals are
 * not static, so neither compiler can keep them in registers across calls. */
#include <stdint.h>

#include "bench.h"

#define NOINLINE __attribute__((noinline))
#define STEPS 4000

int32_t player_x, player_y, velocity_x, velocity_y;
int16_t health = 100, ammo = 30;
uint8_t flags, frame;
uint32_t score, ticks, rng = 0x1234567;
int32_t bounds[2] = {320, 240};

static NOINLINE uint32_t next_random(void) {
    rng ^= rng << 7;
    rng ^= rng >> 9;
    return rng;
}

/* One game step: read and write most of the globals. */
static NOINLINE void step(void) {
    uint32_t r = next_random();
    velocity_x += (int32_t)(r & 7) - 3;
    velocity_y += (int32_t)(r >> 3 & 7) - 3;
    player_x += velocity_x;
    player_y += velocity_y;
    if (player_x < 0 || player_x > bounds[0]) velocity_x = -velocity_x, flags |= 1;
    if (player_y < 0 || player_y > bounds[1]) velocity_y = -velocity_y, flags |= 2;
    if (r % 97 == 0 && ammo > 0) ammo--, score += 10;
    if (r % 89 == 0) health -= 3;
    if (health <= 0) health = 100, score /= 2;
    frame++;
    ticks++;
}

static NOINLINE uint32_t state(void) {
    return (uint32_t)player_x ^ (uint32_t)player_y << 8 ^ score << 16 ^ ticks ^ flags ^ frame
           ^ (uint32_t)health << 4 ^ (uint32_t)ammo << 12;
}

int main(void) {
    uint32_t check = 0;
    for (int i = 0; i < STEPS; i++) {
        step();
        if ((i & 63) == 0) check = check * 3 + state();
    }
    ramsyscall_printf("small-data %08x\n", check ^ state());
    bench_exit(0);
}
