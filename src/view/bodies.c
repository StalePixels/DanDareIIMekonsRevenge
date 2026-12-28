/* Everybody on hardware sprites: four 8-bit patterns of 16 by 16 for a figure of 32 by 24.
 *
 * The rules place a body by cells, and its figure has the last pixels in it. Between two
 * passes a body goes from its old place to its new one. */
#pragma max_allocs_per_node 3000     /* see rules.c */
#include <stdint.h>
#include <arch/zxn.h>
#include <z80.h>

#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "view/view.h"
#include "view/inside.h"

typedef struct {
    uint8_t there;
    int16_t x, y;                   /* of the cell, with what the figure adds */
    int8_t dx, dy;                  /* what the last pass moved him */
    uint8_t figure;                 /* in the patterns, or NONE */
    uint8_t half;                   /* which of his two sets of patterns */
} spot_t;
/* WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a
 * 16K bank, so each has a pointer to it. The plain form has none. */
static spot_t spots_body[BODIES];
static spot_t *const spots = spots_body;

/* How far to the right the body is in the figures 0 to 15 of a kind. */
static const int8_t inside[16] = { 0, 2, 4, 6, 4, 3, 1, -2, 0, 2, 4, 1, 1, 1, 1, 1 };

static const uint8_t *send_from;

/* 1024 bytes to the patterns, from the one that port 0x303B has. */
static void send(void) __naked __preserves_regs(d,e,iyl,iyh)
{
/* for (n = 0; n != 1024; ++n)
 *     z80_outp(0x5B, send_from[n]); */
__asm
    ld hl,(_send_from)
    ld bc,0x005B
    otir
    otir
    otir
    otir
    ret
__endasm;
}

static void sprite_off(uint8_t n)
{
    uint8_t k;

    z80_outp(0x303B, n * 4);
    for (k = 16; k; --k)
        z80_outp(0x57, 0);
}

void bodies_hide(void)
{
    uint8_t n;

    for (n = 0; n != 32; ++n)
        sprite_off(n);
    bodies_new();
}

void bodies_new(void)
{
    uint8_t n;

    for (n = 0; n != BODIES; ++n) {
        spots[n].there = 0;
        spots[n].figure = NONE;
    }
}

static void place(spot_t *s, const body_t *b)
{
    uint8_t f = b->figure - b->base;
    int16_t x, y, d;

    if (b->x == NONE) {
        s->there = 0;
        return;
    }
    x = ((int16_t)b->x << 3) + (f < 16 && b->figure >= b->base && !(b->dir & 0x80) ? inside[f] : 1);
    y = b->y;
    s->dx = s->dy = 0;
    if (s->there) {
        d = x - s->x;
        if (d < 20 && d > -20)
            s->dx = (int8_t)d;
        d = y - s->y;
        if (d < 20 && d > -20)
            s->dy = (int8_t)d;
    }
    s->x = x;
    s->y = y;
    s->there = 1;
}

/* part 1 to 3: a third of the way, two thirds, there. */
void bodies_draw(uint8_t part)
{
    uint8_t n, k, x9, pattern;
    int16_t x, y, sx;
    const body_t *b = bodies;
    spot_t *s = spots;

    for (n = 0; n != BODIES; ++n, ++b, ++s) {
        if (part == 1)
            place(s, b);
        if (!s->there || b->x == NONE) {
            sprite_off(n);
            continue;
        }
        if (s->figure != b->figure) {
            s->figure = b->figure;
            s->half ^= 4;
            ZXN_WRITE_MMU1(PAGE_CUT + (b->figure >> 3));
            send_from = (uint8_t *)0x2000 + ((uint16_t)(b->figure & 7) << 10);
            z80_outp(0x303B, n * 8 + s->half);
            send();
            ZXN_WRITE_MMU1(PAGE_ORIG + 1);
        }
        k = 3 - part;
        x = ((int16_t)b->x << 3) + 32 - (int16_t)s->dx * k / 3;
        y = (int16_t)b->y + 32 - (int16_t)s->dy * k / 3;
        z80_outp(0x303B, n * 4);
        pattern = 0x80 | (n * 8 + s->half);
        for (k = 0; k != 4; ++k) {
            sx = k & 1 ? x + 16 : x;
            x9 = (uint8_t)((uint16_t)sx >> 8) & 1;
            z80_outp(0x57, (uint8_t)sx);
            z80_outp(0x57, (uint8_t)y + (k & 2 ? 16 : 0));
            z80_outp(0x57, x9);
            z80_outp(0x57, pattern + k);
        }
    }
}
