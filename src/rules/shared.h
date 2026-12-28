/* What the two banks of the rules share: rules.c has a pass, and setup.c has what goes
 * before it. The variables are in game/state.c, in main memory. */
#ifndef SHARED_H
#define SHARED_H

#include <stdint.h>
#include <string.h>
#include "rules/rules.h"

#ifdef HOST
#pragma pack(push, 1)              /* the layout of the Next, for the tests */
#endif

#define SOLID  0x80                 /* bits of flag[] */
#define OTHER  0x40                 /* the tile is from set B */
#define WINDOW 0x10
#define HIDE   0x0F                 /* bit n: the cell n to the right is in front */

#ifdef HOST
extern uint8_t tile[772], flag[772], lit[CELLS * 8];
#else
#define lit    ((uint8_t *)0x6640)  /* the play area with one bit for each pixel */
#define tile   ((uint8_t *)0x7940)
#define flag   ((uint8_t *)0x7C44)
#endif

#define N_LIVE 8
extern live_t live[N_LIVE];
extern uint8_t n_here;
extern uint16_t rooms_at;           /* the lists of the rooms */

extern uint8_t last_right;          /* 0: the last key was right */
extern uint16_t idle;
extern uint8_t jump_wait;
extern uint8_t roam;                /* the soul that moves next */

#define MAX_MOVERS 40
typedef struct { uint16_t cell, script; uint8_t still; } mover_t;
extern mover_t movers[MAX_MOVERS];  /* cells with a picture that changes */
extern uint8_t n_movers, beat;
extern uint8_t in_menu;             /* its pictures are all from set C */

typedef struct { uint16_t cell; uint8_t state, time; } door_t;
extern door_t doors[2];
#define NO_CELL 0xFFFF

typedef struct { uint16_t cell; uint8_t x, y, left; } turret_t;
extern turret_t turrets[2];

typedef struct {                    /* the machine that goes across */
    uint8_t at, end;                /* column. Bit 7: on its way home */
    uint8_t delay;
    uint16_t cell, home, drawn;
} crusher_t;
extern crusher_t crusher;
extern uint8_t magnet, magnet2, magnet_kind;

extern uint8_t drops[5];            /* columns of the pulses in the shafts, to NONE */
extern uint8_t n_drops;
extern uint8_t drop_at[2];
typedef struct { uint16_t cell; uint8_t left; } blast_t;
extern blast_t blasts[4];
extern uint8_t n_blasts;

#ifndef STATE_ONLY
/* Each bank has its own copy of these. */

static uint16_t tabw(uint16_t a)
{
    return TAB(a) | (uint16_t)TAB(a + 1) << 8;
}

static uint8_t random8(void)
{
    game.seed = game.seed * 41 + 1;
    return (uint8_t)(game.seed >> 8);
}

static void show(uint16_t cell, uint16_t what)
{
    const uint8_t *g;
    uint8_t *p, n;

    shown[cell] = what;
    if (!all_new) {
        changed[n_changed] = cell;
        if (!++n_changed)
            all_new = 1;
    }
    if (cell >= CELLS)
        return;
    g = ORIG_PTR((what & SET_C ? C_GLYPHS : what & SET_B ? B_GLYPHS : A_GLYPHS) + ((what & 255) << 3));
    p = lit + (cell & 0x3E0) * 8 + (cell & 31);
    for (n = 8; n; --n) {
        *p = *g++;
        p += 32;
    }
}

/* From the set that the cell uses. */
static void show_here(uint16_t cell, uint8_t t)
{
    show(cell, flag[cell] & OTHER ? SET_B | t : t);
}

/* The n-th record of a chain: its first byte, and its length. */
static uint16_t record(uint16_t at, uint8_t n, uint16_t *len)
{
    uint16_t l;

    for (;;) {
        l = ORIG(at) | (uint16_t)ORIG(at + 1) << 8;
        at += 2;
        if (!n)
            break;
        at += l;
        --n;
    }
    *len = l;
    return at;
}

/* Tiles from 7 up are in front of everybody. The cells at the sides are ways out. */
static void finish(void)
{
    uint8_t *f = flag, *t = tile, n;
    uint8_t near = 0;
    uint16_t c;

    if (t[0] >= 7) near |= 2;
    if (t[1] >= 7) near |= 4;
    if (t[2] >= 7) near |= 8;
    t += 3;
    for (c = CELLS; c; --c) {
        near >>= 1;
        if (*t++ >= 7)
            near |= 8;
        *f++ |= near;
    }
    memset(f, HIDE, 128);
    f = flag + 32;
    for (n = 18; n; --n) {
        f[0] &= (uint8_t)~SOLID;
        f[31] &= (uint8_t)~SOLID;
        f += 32;
    }
}

/* Block `from` becomes `to` in the list of a room, for the rest of the game. */
static void swap(uint8_t room, uint8_t from, uint8_t to)
{
    uint16_t len, at = record(rooms_at, room, &len);

    for (; len; len -= 3, at += 3)
        if (ORIG(at) == from)
            ORIG(at) = to;
}

/* Four cells in a row, from this one on: is one solid? */
static uint8_t solid4(uint16_t cell)
{
    const uint8_t *f = flag + cell;

    return (f[0] | f[1] | f[2] | f[3]) & SOLID;
}

/* Below the last cell the original looks at its own record of the player: his line, and
 * bytes that are always above 127. Somebody on his way out at the bottom feels it. */
static uint8_t solid_low(uint16_t cell)
{
    uint8_t n, r = 0, k;
    const body_t *b = bodies;

    for (n = 4; n; --n, ++cell) {
        if (cell < 768) {
            r |= flag[cell];
            continue;
        }
        k = (uint8_t)cell;
        if (k >= 32) {
            k -= 32;
            b = bodies + 1;
        }
        switch (k) {
        case 0:
            r |= b->x;
            break;
        case 1:
            r |= b->y;
            break;
        case 2:
            r |= (uint8_t)b->cell;
            break;
        case 4:
            r |= (uint8_t)(b->figure * 96);
            break;
        case 5:
            r |= SOLID;
            break;
        case 6:
            if (b->drawn)
                r |= (uint8_t)((b->old_y & 0x38) << 2);
            break;
        case 8:
            r |= (uint8_t)b->old_cell;
            break;
        case 10:
            r |= (uint8_t)(b->old_figure * 96);
            break;
        case 11:
            r |= SOLID;
        }
    }
    return r & SOLID;
}

static uint8_t solid8(uint16_t cell)
{
    if (cell >= 768 - 35)
        return solid_low(cell) | solid_low(cell + 32);
    return solid4(cell) | solid4(cell + 32);
}

static void body_new(uint8_t n, uint8_t kind, uint8_t x, uint8_t y)
{
    body_t *b = &bodies[n];

    ++n_here;
    b->x = x;
    b->y = y;
    b->cell = (uint16_t)(y & 0xF8) * 4 + x;
    b->base = TAB(0xF86E + kind);
    b->flags &= (uint8_t)~(F_DYING | F_SEEN | F_BORED);
    b->whim = 0;
    if (!solid8(b->cell + 0x80))
        b->path = 0;
}

/* The cells with a picture that changes. */
static void find_movers(void)
{
    uint16_t c, a, script, l;
    uint8_t t;
    mover_t *m = movers;

    n_movers = 0;
    for (c = CELLS - 1; c; --c) {
        t = tile[c];
        if (!t || flag[c] & OTHER)
            continue;
        for (a = in_menu ? 0xF8FF : 0xF8D1; TAB(a); a += 3)
            if (TAB(a) == t)
                break;
        if (!TAB(a))
            continue;
        script = tabw(a + 1);
        if ((uint8_t)script != 0xFF)
            for (l = 0xF93B; TAB(l); ++l)
                if (TAB(l) == t) {
                    script += random8() & 7;
                    break;
                }
        if (n_movers == MAX_MOVERS)
            continue;
        m->cell = c;
        m->script = script;
        m->still = script < 0x8000;
        ++m;
        ++n_movers;
    }
}

static void live_add(uint8_t kind, uint8_t body, uint8_t soul)
{
    live_t *l = live;

    while (l->kind != NONE)
        ++l;
    l->kind = kind;
    l->body = body;
    l->soul = soul;
    l[1].kind = NONE;
}

static void suit_on(void)
{
    if (game.suit != NONE)
        bodies[0].base = game.suit;
}

static uint8_t doors_still(void)
{
    return doors[0].cell == NO_CELL && doors[1].cell == NO_CELL;
}

#endif
#ifdef HOST
#pragma pack(pop)
#endif
#endif
