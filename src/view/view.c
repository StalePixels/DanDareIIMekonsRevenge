/* The play area and the panel on Layer 2, and everybody on sprites.
 *
 * A tile from 7 up is in front of everybody: its colours have the priority bit of the
 * Layer 2 palette, so the hardware shows them over the sprites. Index 0 is air, and
 * indexes below FRONT belong to what is behind. */
#pragma max_allocs_per_node 3000     /* see rules.c */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "dma/dma.h"
#include "palette/palette.h"
#include "spooge.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/ways.h"
#include "rules/rules.h"
#include "view/view.h"
#include "view/inside.h"

uint8_t page_front = PAGE_L2, page_back = PAGE_L2_B;
/* WORKAROUND(z88dk #3217): z80asm warns "integer range" for an index into an array of a
 * 16K bank, so each has a pointer to it. The plain form has none. */
static uint8_t colours_body[512];
static uint8_t *const colours = colours_body;

/* --- a tile ----------------------------------------------------------------*/

static const uint8_t *from;
static uint8_t *to;

/* 8 rows of 8 bytes, to lines of 256. */
static void tile_copy(void) __naked __preserves_regs(iyl,iyh)
{
/* for (y = 8; y; --y, from += 8, to += 256)
 *     memcpy(to, from, 8); */
__asm
    ld hl,(_from)
    ld de,(_to)
    ld bc,0x08FF
tile_copy_1:
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ldi
    ld a,(hl)                       ; the last one can be at the end of a line
    ld (de),a
    inc hl
    ld a,e
    sub 7
    ld e,a
    inc d
    ld a,7
    add a,c
    ld c,a
    djnz tile_copy_1
    ret
__endasm;
}

/* The backgrounds that are ours: 8 by 8 cells, so the picture depends on the place. */
static uint8_t own(uint16_t t)
{
    switch (t) {
    case 0x001:
    case 0x101:
    case 0x104:
        return 1;
    case 0x004:
        return 2;
    }
    return 0;
}

void tile_at(uint16_t t, uint8_t row, uint8_t col, uint8_t l2)
{
    uint8_t n = own(t);

    ZXN_WRITE_MMU0(l2 + (row >> 2));
    if (n) {
        ZXN_WRITE_MMU1(PAGE_OWN);
        from = (uint8_t *)(n == 2 ? 0x3000 : 0x2000) + ((uint16_t)((row & 7) << 3 | (col & 7)) << 6);
    } else {
        ZXN_WRITE_MMU1(PAGE_TILES + (uint8_t)(t >> 7));
        from = (uint8_t *)0x2000 + ((uint16_t)((uint8_t)t & 127) << 6);
    }
    to = (uint8_t *)((uint16_t)((row & 3) << 3) << 8 | (uint8_t)(col << 3));
    tile_copy();
}

void tile_draw(uint16_t cell, uint8_t l2)
{
    tile_at(shown[cell], (uint8_t)(cell >> 5), (uint8_t)cell & 31, l2);
}

void map_back(void)
{
    ZXN_WRITE_MMU0(PAGE_ORIG);
    ZXN_WRITE_MMU1(PAGE_ORIG + 1);
}

/* --- light -----------------------------------------------------------------*/

static void colours_write(uint8_t tone)
{
    const uint8_t *p = colours;
    uint8_t n = 0, a, b, k;

    ZXN_NEXTREG(0x43, 0x10);
    ZXN_NEXTREG(0x40, 0);
    do {
        a = *p++;
        b = *p++;
        k = (a >> 5) + (a >> 2 & 7) * 2 + (a & 3);      /* 0 to 24 */
        switch (tone) {
        case TONE_FLASH:
            a = ~a;
            break;
        case TONE_WHITE:
            a = 0xFF;
            b |= 1;
            break;
        case TONE_COLD:
            a = k >> 3 << 2 | (k > 12 ? 3 : k > 4 ? 2 : 1) | (k > 18 ? 0x10 : 0);
        }
        ZXN_WRITE_REG(0x44, a);
        ZXN_WRITE_REG(0x44, b);
    } while (++n);
}

static void start(void)
{
    uint8_t n;
    uint8_t *p = colours;

    sp_pal_9bit_save(RPC_SELECT_LAYER_2_PALETTE_0, 0, colours, 0);
    for (n = FRONT, p += FRONT * 2 + 1; n; ++n, p += 2)
        *p = (*p & 1) | 0x80;
    colours_write(TONE_NORMAL);
    ZXN_NEXTREG(0x70, 0x00);
    ZXN_NEXTREG(0x14, 0xE3);
    ZXN_NEXTREG(0x4A, 0x00);
    ZXN_WRITE_REG(0x4B, PIC_TRANSPARENT);
    ZXN_NEXTREG(0x15, 0x41);        /* sprites on, over Layer 2, the player on top */
    ZXN_NEXTREG(0x1C, 0x02);
    ZXN_NEXTREG(0x19, 0);
    ZXN_NEXTREG(0x19, 255);
    ZXN_NEXTREG(0x19, 0);
    ZXN_NEXTREG(0x19, 151);         /* ROWS * 8 - 1 */
    bodies_hide();
}

/* --- the whole picture -----------------------------------------------------*/

static void flip(void)
{
    uint8_t n = page_front;

    page_front = page_back;
    page_back = n;
    frame_wait();
    ZXN_WRITE_REG(0x12, page_front >> 1);
}

static void room(void)
{
    uint16_t c;

    for (c = 0; c != 768; ++c)
        tile_draw(c, page_back);
    map_back();
    n_changed = all_new = 0;
    bodies_new();
    bar(page_back);
    flip();
}

static void clear(void)
{
    uint8_t n;

    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU0(page_back + n);
        sp_dma_fill((void *)0, 0x2000, 0);
    }
    map_back();
    bodies_hide();
    flip();
}

/* --- the panel -------------------------------------------------------------*/

static uint8_t bar_is;

/* 64 pixels, 5 lines from line 161, column 22 on. */
void bar(uint8_t l2)
{
    uint8_t w = souls[0].life >> 2, x, y, c;
    uint8_t *p;

    bar_is = w;
    if (shown[767] == SET_C)        /* a menu or an end: there is no panel */
        return;
    ZXN_WRITE_MMU0(l2 + 5);
    for (y = 0; y != 5; ++y) {
        p = (uint8_t *)((uint16_t)(y + 1) << 8 | 22 * 8);
        for (x = 0; x != 64; ++x) {
            c = x < w ? BAR_FULL + (y == 0 ? 0 : y == 4 ? 2 : 1) + (x < 16 ? 3 : 0) : BAR_EMPTY + (y == 0 || y == 4);
            *p++ = c;
        }
    }
    map_back();
}

static void put(uint16_t cell, uint16_t t)
{
    if (shown[cell] == t)
        return;
    shown[cell] = t;
    tile_draw(cell, page_front);
}

static void digits(void)
{
    uint8_t n;
    static const uint8_t at[5] = { 29, 28, 26, 25, 23 };

    for (n = 0; n != 8; ++n)
        put(22 * 32 + 29 - n, SET_C | game.score[n]);
    for (n = 0; n != 5; ++n)
        put(21 * 32 + at[n], SET_C | game.clock[n]);
    map_back();
}

static void lives(void)
{
    uint8_t n;

    for (n = 0; n != 6; ++n)
        put(TAB(0xFC44 + 2 * n) | (uint16_t)TAB(0xFC45 + 2 * n) << 8, SET_C | (n < game.lives ? 0x5D : ' '));
    map_back();
}

/* --- tiles that move -------------------------------------------------------*/

static uint8_t rolled, tint;

/* The same as the rules do with the original's bits: see movers_beat. */
static void tiles_roll(void)
{
    uint16_t a, at;
    uint8_t k, n, y, t;
    uint8_t *p;
    uint8_t row[8];

    for (a = 0xF906; (k = TAB(a)) != 0; a += 3) {
        at = (TAB(a + 1) | (uint16_t)TAB(a + 2) << 8) - A_GLYPHS;
        ZXN_WRITE_MMU1(PAGE_TILES + (at >= 1024));
        p = (uint8_t *)0x2000 + ((at & 1023) << 3);
        if (k == 1) {
            memcpy(row, p, 8);
            memcpy(p, p + 8, 56);
            memcpy(p + 56, row, 8);
        } else if (k == 2) {
            memcpy(row, p + 56, 8);
            for (n = 7; n; --n)
                memcpy(p + n * 8, p + n * 8 - 8, 8);
            memcpy(p, row, 8);
        } else if (k == 4)
            for (y = 8; y; --y, p += 8) {
                t = p[7];
                for (n = 7; n; --n)
                    p[n] = p[n - 1];
                p[0] = t;
            }
    }
    map_back();
}

/* The lights of the chargers: three colours go through a ramp. */
static const uint8_t glow[8] = { 0x25, 0x2E, 0x57, 0x9F, 0xDF, 0x9F, 0x57, 0x2E };

static void lights(void)
{
    uint8_t n;

    ++tint;
    ZXN_NEXTREG(0x43, 0x10);
    ZXN_WRITE_REG(0x40, GLOW);
    for (n = 0; n != 3; ++n) {
        ZXN_WRITE_REG(0x44, glow[(tint + n) & 7]);
        ZXN_NEXTREG(0x44, 0x80);
    }
}

/* --- shots -----------------------------------------------------------------*/

static void beams_draw(void)
{
    const beam_t *b = beams;
    uint8_t n, bits, line, mine;
    uint8_t *p, *q;

    for (n = n_beams; n; --n, ++b) {
        tile_draw(b->cell, page_front);
        bits = b->bits;
        if (!bits)
            continue;
        line = b->line;
        p = (uint8_t *)((uint16_t)(((uint8_t)(b->cell >> 5) & 3) << 3 | line) << 8 | ((uint8_t)b->cell & 31) << 3);
        mine = bits == 0xFF;
        q = p;
        do {
            if (bits & 0x80) {
                *q = mine ? BEAM : BEAM + 1;
                if (line)
                    *(q - 256) = BEAM + 2;
                if (line != 7)
                    *(q + 256) = BEAM + 2;
            }
            ++q;
            bits <<= 1;
        } while (bits);
    }
    map_back();
}

/* --- a frame ---------------------------------------------------------------*/

static void frame(uint8_t part)
{
    uint8_t n;

    bodies_draw(part);
    if (all_new) {
        room();
        return;
    }
    if (rolled != rolls) {
        rolled = rolls;
        tiles_roll();
        lights();
    }
    for (n = 0; n != n_changed; ++n)
        tile_draw(changed[n], page_front);
    n_changed = 0;
    if (n_beams) {
        beams_draw();
        n_beams = 0;
    }
    if (part == 2) {
        digits();
        if (bar_is != souls[0].life >> 2)
            bar(page_front);
    }
    map_back();
}

void *view_run(void *request)
{
    const request_t *q = request;
    uint8_t n = (uint8_t)q->n;

    switch (q->what) {
    case V_START:
        start();
        break;
    case V_ROOM:
        room();
        break;
    case V_FRAME:
        frame(n);
        break;
    case V_PANEL:
        digits();
        lives();
        bar(page_front);
        break;
    case V_TONE:
        colours_write(n);
        break;
    case V_CLEAR:
        clear();
        break;
    case V_SCROLL:
        front_scroll(q->n);
        break;
    case V_STARS:
        front_stars(n);
        break;
    case V_DUST:
        front_dust(n);
        break;
    case V_LIGHT:
        front_light(n);
        break;
    }
    return 0;
}
