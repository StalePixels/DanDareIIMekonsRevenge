/* The ways to the two halves of the rules, and a look inside them, for the tests. */
#include <stdio.h>
#include "rules/shared.h"
#include "game/ways.h"

uint16_t rules(uint8_t what, uint16_t n)
{
    uint16_t r = what >= R_SETUP ? rules_setup(what, n) : rules_play(what, n);

    if (what == R_ENTER)
        rules_play(R_WELCOME, 0);
    return r;
}

const uint8_t *in_tile(void) { return tile; }
const uint8_t *in_flag(void) { return flag; }
const uint8_t *in_lit(void) { return lit; }
const live_t *in_live(void) { return live; }
void in_start(void) { game.tick = 25; drop_at[0] = 0x0A; drop_at[1] = 0x29; }
void in_list(char *to)
{
    char *p = to;
    uint8_t n;

    for (n = 0; n != 2; ++n) {
        p += sprintf(p, "door %d %d %d ", doors[n].cell == NO_CELL ? -1 : doors[n].cell, doors[n].state, doors[n].time);
        p += sprintf(p, "gun %d ", turrets[n].cell == NO_CELL ? -1 : turrets[n].cell);
    }
    sprintf(p, "crusher %d %d %d magnets %d %d here %d idle %d roam %d", crusher.at, crusher.end, crusher.delay, magnet, magnet2, n_here, idle, roam);
}
