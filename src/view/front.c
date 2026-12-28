/* The menu's scrolling box, the stars, and the pictures that go to pieces. */
#pragma max_allocs_per_node 3000     /* see rules.c */
#include <stdint.h>
#include <arch/zxn.h>

#include "dma/dma.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "view/view.h"
#include "view/inside.h"

static uint16_t seed = 0x1234;

static uint8_t any(void)
{
    seed = seed * 41 + 1;
    return (uint8_t)(seed >> 8);
}

/* --- the box, 8 rows from row 16 on -----------------------------------------*/

void front_scroll(uint16_t cell)
{
    uint8_t n;

    for (n = 4; n != 6; ++n) {      /* 32 lines in one go: the last 8 pixels of a line are new */
        ZXN_WRITE_MMU0(page_front + n);
        sp_dma_copy((void *)8, (void *)0, 0x2000 - 8);
    }
    for (n = 16; n != 24; ++n, cell += 32)
        tile_at(SET_C | PAGES[cell], n, 31, page_front);
    map_back();
}

/* --- stars ------------------------------------------------------------------*/

#define STARS 25
typedef struct {
    uint8_t x, y, speed, on;
} star_t;
/* WORKAROUND(z88dk #3217): see bodies.c. */
static star_t stars_body[STARS];
static star_t *const stars = stars_body;

void front_stars(uint8_t new_ones)
{
    uint8_t n, speed = 1;
    uint8_t *p;

    for (n = 0; n != STARS; ++n) {
        if (new_ones) {
            stars[n].x = any();
            stars[n].y = any() & 127;
            stars[n].on = 0;
            if (++speed == 4)
                speed = 1;
            stars[n].speed = speed;
            continue;
        }
        ZXN_WRITE_MMU0(page_front + (stars[n].y >> 5));
        p = (uint8_t *)((uint16_t)(stars[n].y & 31) << 8 | stars[n].x);
        if (stars[n].on)
            *p = 0;
        stars[n].x += stars[n].speed;
        p = (uint8_t *)((uint16_t)(stars[n].y & 31) << 8 | stars[n].x);
        stars[n].on = !*p;          /* it goes behind the picture */
        if (stars[n].on)
            *p = STAR - 1 + stars[n].speed;
    }
    map_back();
}

/* --- dust -------------------------------------------------------------------*/

#define DUST 766
typedef struct {
    uint8_t x, y;                   /* x in 2 pixels. y NONE: gone */
    uint8_t way, colour;
} dust_t;
#define dust ((dust_t *)0x2000)

void front_dust(uint8_t start)
{
    uint16_t n, tries = 30000;
    dust_t *d = dust;
    uint8_t *p;

    ZXN_WRITE_MMU1(PAGE_DUST);
    dust_left = 0;
    for (n = DUST; n; --n, ++d) {
        if (start) {
            do {
                d->x = any() & 127;
                d->y = any() & 127;
                ZXN_WRITE_MMU0(page_front + (d->y >> 5));
                p = (uint8_t *)((uint16_t)(d->y & 31) << 8 | (uint8_t)(d->x << 1));
            } while (!*p && --tries);
            d->colour = *p;
            d->way = (any() & 15) << 1;
            if (!tries) {
                d->y = NONE;
                tries = 1;
            }
            continue;
        }
        if (d->y == NONE)
            continue;
        ZXN_WRITE_MMU0(page_front + (d->y >> 5));
        p = (uint8_t *)((uint16_t)(d->y & 31) << 8 | (uint8_t)((d->x & 0x7C) << 1));
        p[0] = p[1] = p[2] = p[3] = p[4] = p[5] = p[6] = p[7] = 0;
        d->x += TAB(0xF731 + d->way);
        d->y += TAB(0xF732 + d->way);
        if ((d->x | d->y) & 0x80) {
            d->y = NONE;
            continue;
        }
        ZXN_WRITE_MMU0(page_front + (d->y >> 5));
        p = (uint8_t *)((uint16_t)(d->y & 31) << 8 | (uint8_t)(d->x << 1));
        p[0] = p[1] = d->colour;
        ++dust_left;
    }
    map_back();
}

/* --- the pod ----------------------------------------------------------------*/

void front_light(uint8_t column)
{
    uint8_t off = column & 0x80;
    uint8_t *p = (uint8_t *)((uint16_t)(90 & 31) << 8 | (uint8_t)(column << 3));

    ZXN_WRITE_MMU0(page_front + (90 >> 5));
    if (off || !(p[0] | p[3] | p[4] | p[7])) {
        p[4] = off ? 0 : STAR + 2;
        p[259] = p[260] = p[261] = off ? 0 : STAR + 2;
    }
    map_back();
}
