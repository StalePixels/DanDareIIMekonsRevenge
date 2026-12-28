/* Reads the log of rules.lua: the state before each pass on the Next. Runs each pass with
 * the same rules here, and compares with the state before the next one. */
#include <stdio.h>
#include <string.h>
#include "rules/shared.h"
#include "game/ways.h"

uint8_t memory[65536];
static unsigned calls, answer;
uint8_t chance(void) { return answer >> calls++ & 1; }
void show_flash(void) {}

static struct { const char *name; void *at; unsigned size; } vars[] = {
#define V(x) { #x, &x, sizeof x }
    V(game), V(bodies), V(shots), V(souls), V(windows), V(live), V(n_here), V(rooms_at), V(last_right), V(idle), V(jump_wait), V(roam), V(movers),
    V(n_movers), V(beat), V(in_menu), V(doors), V(turrets), V(crusher), V(magnet), V(magnet2), V(magnet_kind), V(drops), V(n_drops), V(drop_at), V(blasts), V(n_blasts)
};
#define N (sizeof vars / sizeof *vars)
#define BIG 9000
typedef struct { uint8_t glyphs[2048], area[0x1908], var[BIG]; } state_t;

static void put(const state_t *s)
{
    unsigned i, k = 0;
    memcpy(memory + 0x9800, s->glyphs, 2048);
    memcpy(lit, s->area, sizeof lit);
    memcpy(tile, s->area + 0x1300, 772);
    memcpy(flag, s->area + 0x1604, 772);
    for (i = 0; i < N; k += vars[i++].size) memcpy(vars[i].at, s->var + k, vars[i].size);
}

static int read_state(FILE *f, state_t *s)
{
    unsigned i, k = 0;
    for (i = 0; i < N; ++i) k += vars[i].size;
    return fread(s->glyphs, 1, 2048, f) == 2048 && fread(s->area, 1, 0x1908, f) == 0x1908 && fread(s->var, 1, k, f) == k;
}

static const char *differs(const state_t *s)
{
    unsigned i, k = 0;
    uint8_t *g = (uint8_t *)vars[0].at;
    if (memcmp(tile, s->area + 0x1300, 768)) return "tile";
    if (memcmp(flag, s->area + 0x1604, 768)) return "flag";
    if (memcmp(lit, s->area, sizeof lit)) {
        static char t[80];
        for (i = 0; lit[i] == s->area[i]; ++i) ;
        sprintf(t, "lit, line %u column %u: here %02x, on the Next %02x", i >> 5, i & 31, lit[i], s->area[i]);
        return t;
    }
    ((game_t *)(void *)s->var)->beam = ((game_t *)g)->beam;      /* the sound counts it down */
    for (i = 0; i < N; k += vars[i++].size)
        if (memcmp(vars[i].at, s->var + k, vars[i].size)) return vars[i].name;
    return 0;
}

int main(int n, char **v)
{
    static state_t now, next;
    FILE *f;
    int tag, keys, tag2, keys2, passes = 0, same = 0, i, e;
    const char *why = 0;

    if (n == 2) {                   /* the sizes, for the probe */
        for (i = 0; i < (int)N; ++i) printf("%sv_%u", i ? "+" : "", vars[i].size);
        return 0;
    }
    f = fopen(v[1], "rb"); fread(memory, 1, 65536, f); fclose(f);
    f = fopen(v[2], "rb");
    tag = fgetc(f); keys = fgetc(f);
    if (tag == 'R') fread(memory + 0x6400, 1, 0x3400, f);
    if (!read_state(f, &now)) return puts("no log"), 1;
    while ((tag2 = fgetc(f)) != EOF) {
        static uint8_t lists[0x3400];
        keys2 = fgetc(f);
        if (tag2 == 'R') fread(lists, 1, 0x3400, f);
        if (!read_state(f, &next)) break;
        ++passes;
        if (tag2 == 'P') {
            for (answer = 0; answer < 4; ++answer) {        /* a gun takes one bit by chance */
                put(&now);
                calls = 0;
                for (e = i = 0; i < 3 && !e; ++i) { step = i; e = rules_play(R_STEP, keys); }
                why = e ? "event" : differs(&next);
                if (!why) break;
            }
            if (why) { printf("pass %d, room %02x, keys %02x: %s\n", passes, game.room, keys, why); if (++same > 5) return 1; }
        } else
            memcpy(memory + 0x6400, lists, 0x3400);
        now = next; keys = keys2; tag = tag2;
    }
    printf("%d passes on the Next, %d different\n", passes, same);
    return same != 0;
}
