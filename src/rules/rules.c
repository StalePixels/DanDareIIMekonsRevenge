/* The rules of the game, from docs/map.md. The Next's hardware is not in here, so that
 * test/rules can run them on a computer beside the original.
 *
 * A pass is three steps of 1/50 s. Its order is part of the game: random numbers, and
 * shots that stop at a lit pixel, depend on it. */
#ifndef HOST
/* The search of zsdcc is as deep here in a release as in a debug build: the deepest one takes
 * very long, and with this both builds have the same code. */
#pragma max_allocs_per_node 3000
#endif
#include <stdint.h>
#include "rules/shared.h"
#include "game/ways.h"

/* --- the room --------------------------------------------------------------*/

static uint8_t leave;               /* 1 up, 2 down, 3 left, 4 right */
static uint8_t target;              /* the tile that a shot hit */
static uint16_t target_cell;
static uint8_t struck;              /* the kind that a shot hit, or NONE */

/* --- tiles that move -------------------------------------------------------*/

/* Bits of tiles go round in place, and the cells that move show their next tile. */
static void movers_beat(void)
{
    mover_t *m = movers;
    uint8_t n, k, t, *g;
    uint16_t a;

    beat = (beat + 1) & 7;
    for (n = n_movers; n; --n, ++m) {
        if (!m->still && !beat) {
            if (TAB(++m->script) == 0xFE) {
                do
                    --m->script;
                while (TAB(m->script) != 0xFE);
                ++m->script;
            }
        }
        if (!(flag[m->cell] & WINDOW))
            show(m->cell, (in_menu ? SET_C : SET_A) | (m->still ? (uint8_t)m->script : TAB(m->script)));
    }
    for (a = 0xF906; (k = TAB(a)) != 0; a += 3) {
        g = ORIG_PTR(tabw(a + 1));
        if (k == 1) {               /* up a row */
            t = g[0];
            for (n = 0; n != 7; ++n)
                g[n] = g[n + 1];
            g[7] = t;
        } else if (k == 2) {        /* down a row */
            t = g[7];
            for (n = 7; n; --n)
                g[n] = g[n - 1];
            g[0] = t;
        } else if (k == 4)          /* a pixel to the right */
            for (n = 0; n != 8; ++n)
                g[n] = g[n] >> 1 | g[n] << 7;
    }
    ++rolls;
}

/* --- windows with a text ---------------------------------------------------*/

static void put_c(uint16_t cell, uint8_t c)
{
    if (cell < 768)
        show(cell, SET_C | c);
}

static uint16_t text_end;           /* after the last text that was shown, or 0 */

#define ANYWHERE 0xFFFF

/* At this cell, or where there is a window. Gives 1 when both are in use: no text. */
static uint8_t message_at(uint16_t a, uint16_t at)
{
    window_t *w = windows;
    uint16_t cell, c, back = 0;
    uint8_t n, x, y, left, ch;

    if (w->there != NONE) {
        ++w;
        if (w->there != NONE)
            return 1;
    }
    w->w = TAB(a);
    w->h = TAB(a + 1);
    a += 2;
    w->there = 0;
    w->cell = w == windows ? 0 : (uint16_t)(ROWS - 2 - w->h) * 32 + 30 - w->w;
    if (at != ANYWHERE)
        w->cell = at;
    w->time = 70;
    cell = w->cell;
    for (y = w->h + 2; y; --y) {
        c = cell;
        for (x = w->w + 2; x; --x, ++c) {
            flag[c] |= 1 | WINDOW;
            if (c) flag[c - 1] |= 2;
            if (c > 1) flag[c - 2] |= 4;
            if (c > 2) flag[c - 3] |= 8;
        }
        cell += 32;
    }
    cell = w->cell;
    put_c(cell, 3);
    for (n = w->w; n; --n)
        put_c(++cell, 6);
    put_c(cell + 1, 4);
    cell = w->cell;
    for (y = w->h; y; --y) {
        cell += 32;
        c = cell;
        put_c(c, 0x65);
        left = w->w;
        while (left) {
            ch = TAB(a++);
            if (!ch && back) {      /* the end of a name */
                a = back;
                back = 0;
                continue;
            }
            if (!ch || ch == '#')
                break;
            if (ch == 'n' || ch == 'p') {
                back = a;
                a = ch == 'n' ? 0xFBEC : game.mode ? 0xFBF9 : 0xFBF4;
                continue;
            }
            put_c(++c, ch);
            --left;
        }
        for (; left; --left)
            put_c(++c, ' ');
        put_c(c + 1, 7);
    }
    cell += 32;
    put_c(cell, 1);
    for (n = w->w; n; --n)
        put_c(++cell, 8);
    put_c(cell + 1, 2);
    text_end = a;
    return 0;
}

static uint8_t message(uint16_t a)
{
    return message_at(a, ANYWHERE);
}

static void window_beat(window_t *w)
{
    uint8_t x, y;
    uint16_t cell, c;

    if (w->there == NONE || --w->time)
        return;
    w->there = NONE;
    cell = w->cell;
    for (y = w->h + 2; y; --y) {
        for (x = 1; x != 4; ++x)
            if (cell >= x)
                flag[cell - x] &= 0xE0;
        c = cell;
        for (x = w->w + 2; x; --x, ++c) {
            flag[c] &= 0xE0;
            show_here(c, tile[c]);
        }
        cell += 32;
    }
    finish();
}

static void windows_beat(void)
{
    window_beat(&windows[0]);
    window_beat(&windows[1]);
}

/* --- a score, digit by digit -----------------------------------------------*/

static void score_add(uint16_t a)
{
    uint8_t *d = game.score, *c, n;

    for (; (n = TAB(a)) != 0xFF; ++a, ++d) {
        *d += n;
        if (*d <= '9')
            continue;
        *d -= 10;
        c = d;
        for (;;) {
            ++c;
            if (++*c <= '9')
                break;
            *c = '0';
        }
    }
}

/* --- figures in the bits of the play area ----------------------------------*/

static void figure(uint8_t n, uint8_t x, uint8_t y, uint16_t cell, uint8_t draw)
{
    const uint8_t *g = ORIG_PTR(FIGURES + n * 96);
    uint8_t *p = lit + (uint16_t)y * 32 + x, *f = flag + cell;
    uint8_t row, hide = *f;
    int16_t last = 3;               /* the 4th byte. From the right edge it goes round, 8 lines down */

    for (row = 24; row && y != ROWS * 8; --row) {
        if (x == 0x1D) {
            last = (y & 0x38) == 0x38 ? 3 - 57 * 32 : 3 + 7 * 32;
            if (y >= (ROWS - 1) * 8)
                hide |= 8;
        }
        if (draw) {
            if (!(hide & 1)) p[0] |= g[0];
            if (!(hide & 2)) p[1] |= g[1];
            if (!(hide & 4)) p[2] |= g[2];
            if (!(hide & 8)) p[last] |= g[3];
        } else {
            if (!(hide & 1)) p[0] &= (uint8_t)~g[0];
            if (!(hide & 2)) p[1] &= (uint8_t)~g[1];
            if (!(hide & 4)) p[2] &= (uint8_t)~g[2];
            if (!(hide & 8)) p[last] &= (uint8_t)~g[3];
        }
        g += 4;
        p += 32;
        if (!(++y & 7)) {
            f += 32;
            hide = *f;
        }
    }
}

static void body_draw(body_t *b)
{
    if (b->drawn)
        figure(b->old_figure, b->old_x, b->old_y, b->old_cell, 0);
    b->drawn = 0;
    if (b->x == NONE || b->y >= 0xA8)
        return;
    figure(b->figure, b->x, b->y, b->cell, 1);
    b->drawn = 1;
    b->old_figure = b->figure;
    b->old_x = b->x;
    b->old_y = b->y;
    b->old_cell = b->cell;
}

/* --- to move ---------------------------------------------------------------*/

static uint8_t bobs(const body_t *b)
{
    return b->path && TAB(b->path) != 0x80;
}

static void script_start(body_t *b, uint8_t n)
{
    b->dir |= 0x80;
    b->script = tabw(0xF978 + n * 2);
}

static void bob(body_t *b)
{
    uint8_t v = TAB(b->path++), d;

    b->vy = (int8_t)v;
    if (!v)
        return;
    if (v & 0x80) {                 /* down */
        d = (uint8_t)-v;
        if (((b->y & 7) + d) & 0xF8)
            b->cell += 32;
        b->y += d;
    } else {
        if ((b->y & 7) < v) {
            if (b->y < v)
                return;
            b->cell -= 32;
        }
        b->y -= v;
    }
}

#define PATH_LAND 0xF7F4            /* he sinks into his cushion of air */

static void fall(body_t *b)
{
    uint8_t d = (uint8_t)-b->vy;
    uint16_t to;

    if (b->y >= 0x92) {
        leave = 2;
        return;
    }
    if (((b->y & 7) + d) & 0xF8) {
        to = b->cell + 32;
        if (solid4(to + 0x80)) {
            b->vy = 0;
            if (!b->path) {
                b->path = PATH_LAND;
                bob(b);
            }
            return;
        }
        if (solid4(to + 0x60)) {
            b->vy = 7;
            return;
        }
        b->cell = to;
    }
    b->y += d;
}

static void rise(body_t *b)
{
    uint8_t d = (uint8_t)b->vy;

    if (b->y < d) {
        leave = 1;
        return;
    }
    if ((b->y & 7) < d) {
        if (solid4(b->cell - 32)) {
            b->y &= 0xF8;
            b->vy = 0;
            return;
        }
        b->cell -= 32;
    }
    b->y -= d;
    b->path = 0;
}

/* Gives the keys with his flags in them. With F_SEEN he fires all the time, and dying is
 * a key down: faults of the original. */
static uint8_t up_down(body_t *b, uint8_t keys)
{
    if (b->x == NONE)
        return keys;
    keys |= b->flags & 0x7F;
    b->flags &= (uint8_t)~F_PUSH;
    if (bobs(b)) {
        bob(b);
        return keys;
    }
    if (keys & K_UP) {
        if (b->vy != 7)
            ++b->vy;
    } else if (b->vy != -7) {
        b->vy -= 2;
        if (b->vy == -8)
            b->vy = -7;
    }
    if (b->vy < 0)
        fall(b);
    else if (b->vy)
        rise(b);
    return keys;
}

static void knock(body_t *b, uint8_t n)
{
    b->vx = b->vx & 0x80 ? (uint8_t)-b->vx >> 1 : (uint8_t)-(b->vx >> 1);
    script_start(b, n);
}

static void to_right(body_t *b)
{
    uint8_t d = b->dir;
    uint16_t to;

    if (b->x >= 0x1D) {
        leave = 4;
        return;
    }
    idle = 0;
    if (d & 0x80)
        return;
    if (d == 15)
        d = 0;
    d += (b->vx >> 3 & 3) + 1;
    b->dir = d;
    if (d < 11)
        return;
    b->dir = d - 4;
    to = b->cell + 1;
    if ((flag[to + 3] | flag[to + 0x23] | flag[to + 0x43]) & SOLID || (!bobs(b) && flag[to + 0x83] & SOLID)) {
        knock(b, 0);
        return;
    }
    if (flag[to + 0x63] & SOLID) {  /* a step up */
        b->vy = 3;
        script_start(b, 0);
        return;
    }
    ++b->x;
    b->cell = to;
    if (!solid8(to + 0x80))
        b->path = 0;
}

static void to_left(body_t *b)
{
    uint8_t d = b->dir, s;
    uint16_t to;

    if (!b->x) {
        leave = 3;
        return;
    }
    idle = 0;
    if (d & 0x80)
        return;
    if (d == 15)
        d = 0;
    s = ((uint8_t)~b->vx >> 3 & 3) + 1;
    b->dir = d - s;
    if (d >= s)
        return;
    b->dir += 4;
    to = b->cell - 1;
    if ((flag[to] | flag[to + 0x20] | flag[to + 0x40]) & SOLID || (!bobs(b) && flag[to + 0x80] & SOLID)) {
        knock(b, 1);
        return;
    }
    --b->x;
    b->cell = to;
    if (!solid8(to + 0x80))
        b->path = 0;
}

static void left_right(body_t *b, uint8_t keys)
{
    uint8_t v = b->vx, way = 0;

    if (b->x == NONE)
        return;
    if (keys & K_LEFT)
        way = 1;
    else if (keys & K_RIGHT)
        way = 2;
    else if (!v && b->dir >= 4 && b->dir < 7)
        way = last_right ? 1 : 2;   /* he does not stop while he turns */
    if (way == 1) {
        if (b == bodies)
            last_right = 1;
        if (v >= 0xFD)
            --v;
        else if (v < 0xE1 || v > 0xE3)
            v -= 3;
    } else if (way == 2) {
        if (b == bodies)
            last_right = 0;
        if (v < 4)
            ++v;
        else if (v < 0x1D || v > 0x1F)
            v += 3;
    } else if (v & 0x80) {
        ++v;
    } else if (v) {
        --v;
    }
    b->vx = v;
    if (solid8(b->cell + 0x40))
        b->vy = 7;
    if (!v)
        return;
    if (v & 0x80)
        to_left(b);
    else
        to_right(b);
}

/* Out of the room, to the one that `leave` says. */
static void gone(uint8_t n)
{
    uint8_t i, k;

    --n_here;
    bodies[n].x = NONE;
    for (i = 0; live[i].kind != NONE; ++i) {
        if (live[i].body != n)
            continue;
        k = live[i].soul;
        do {
            live[i] = live[i + 1];
        } while (live[i++].kind != NONE);
        souls[k].room += TAB(0xF7F0 - 1 + leave);
        return;
    }
}

/* --- shots -----------------------------------------------------------------*/

/* It takes 8 from a life, or it ends it. Gives 1 when the shot stops here. */
static uint8_t hurt(uint8_t n, soul_t *s)
{
    body_t *b = &bodies[n];
    uint8_t busy;

    if (s->life >= 8) {
        s->life -= 8;
        return 1;
    }
    if (b->flags & F_DYING)
        return 0;
    b->flags |= F_DYING;
    b->vy = -3;
    b->vx = 0;
    script_start(b, b->dir < 4 ? 2 : 3);
    if (n)
        return 0;
    game.dead = NONE;
    busy = message(game.mode ? 0xFA6D : 0xFA57);
    return busy;
}

static uint8_t hit(uint8_t col, uint8_t line)
{
    uint8_t i;
    body_t *b;

    for (i = 0; live[i].kind != NONE; ++i) {
        b = &bodies[live[i].body];
        if ((uint8_t)(col - b->x) > 3 || b->y >= line || (uint8_t)(b->y + 24) < line)
            continue;
        struck = b->base;
        return hurt(live[i].body, &souls[live[i].soul]);
    }
    return 0;
}

/* A shot leaves a gun, that is at column x with its top at line y. */
static void shot_new(uint8_t left, uint8_t x, uint8_t y, uint16_t gun)
{
    uint8_t col, line = y + 8, n = 1, bits, t, over = 0;
    uint16_t cell = gun + (left ? 0x1F : 0x24), c = cell;
    const uint8_t *p, *f = flag + cell;
    shot_t *s;

    if (left && x < 2)
        return;
    col = left ? x - 1 : x + 4;
    p = lit + (uint16_t)line * 32 + col;
    text_end = 0;
    for (;;) {
        bits = *f;
        t = over ? 0 : tile[c];
        if (bits & SOLID || (left && bits & 1 && (t == 0x5C || t == 0x7C))) {
            if (!(bits & SOLID))
                t = 0x5C;
            target_cell = c;
            target = t != 0x5C ? t : bits & OTHER ? 1 : 0x5C;
            break;
        }
        if (bits & 1) {
            if (hit(col, line))
                break;
            if (text_end && !over) {        /* the text of his death takes the place of the */
                f = TAB_PTR(text_end);      /* room for this shot: a fault of the original */
                over = 1;
            }
        } else if (*p) {
            hit(col, line);
            break;
        }
        ++n;
        if (left) {
            --c;
            --f;
            --p;
            --col;
            if (--x == 1)
                break;
        } else {
            ++c;
            ++f;
            ++p;
            ++col;
            if (++x == 0x1B)
                break;
        }
    }
    for (s = shots; s->row; ++s)
        if (s == shots + SHOTS - 1)
            return;
    s->row = 1;
    s->left = left;
    s->cell = cell;
    s->life = 39;
    n |= line << 5;                 /* a gun near the edge spoils its own line: as it was */
    s->line = n >> 5;
    s->count = n & 31;
}

static void shoot(body_t *b)
{
    uint8_t n;
    const shot_t *s = shots;

    if (b->reload)
        return;
    b->reload = b == bodies ? game.gun : 2;
    for (n = SHOTS; n; --n, ++s)    /* one shot to a line */
        if (s->row && (uint8_t)((uint8_t)(s->cell >> 2 & 0xF8) + s->line - 8) == b->y)
            return;
    if (b->dir < 4)
        shot_new(1, b->x, b->y, b->cell);
    else if (b->dir >= 7 && b->dir < 11 && b->x < 0x1A)
        shot_new(0, b->x, b->y, b->cell);
}

static void shots_beat(void)
{
    shot_t *s = shots;
    uint8_t n, k, bits, seen;
    uint16_t c, a;
    uint8_t *p;
    beam_t *b = beams;

    for (n = 0; n != BODIES; ++n)
        if (bodies[n].reload)
            --bodies[n].reload;
    game.beam = 0;
    n_beams = 0;
    for (n = SHOTS; n; --n, ++s) {
        if (!s->row)
            continue;
        a = 0xF82D + s->life;
        s->life -= 2;
        c = s->cell;
        p = lit + (c & 0x3E0) * 8 + (uint16_t)s->line * 32 + (c & 31);
        seen = 0;
        ++game.beam;
        for (k = s->count; k; --k, ++a) {
            bits = TAB(a);
            if (!(flag[c] & 1) && bits != 6) {
                *p = bits;
                if (bits)
                    seen = 1;
                if (n_beams != BEAMS) {
                    b->cell = c;
                    b->line = s->line;
                    b->bits = bits;
                    ++b;
                    ++n_beams;
                }
            }
            if (s->left) {
                --c;
                --p;
            } else {
                ++c;
                ++p;
            }
        }
        if (s->life & 0x80 || !seen)
            s->row = 0;
    }
}

/* --- those who come and go -------------------------------------------------*/

static uint8_t body_free(void)
{
    uint8_t n;

    if (n_here != 3)
        for (n = 0; n != BODIES; ++n)
            if (bodies[n].x == NONE)
                return n;
    return NONE;
}

/* Lines 24 to 112 of column x: the first with a free place. NONE: no place. */
static uint8_t free_line(uint8_t x)
{
    uint8_t y;
    uint16_t c = 0x60 + x;

    for (y = 0x18; y != 0x78; y += 8, c += 32)
        if (!(solid8(c) | solid4(c + 64)))
            return y;
    return NONE;
}

static void come_in(uint8_t s, uint8_t room, uint8_t way)
{
    uint8_t n, x, y, vx = 0;
    int8_t vy = 2;
    soul_t *w = &souls[s];

    if (room == NONE)
        return;
    if (room != game.room) {        /* to a room where nobody looks */
        w->room = room;
        return;
    }
    n = body_free();
    if (n == NONE)
        return;
    if (way == 2) {                 /* down from the room above */
        for (x = 1; solid8(x); ++x)
            if (x == 0x1A)
                return;
        x = 16;
        y = 9;
        vy = -7;
        vx = bodies[n].vx;
    } else {
        y = free_line(way ? 1 : 0x1D);
        if (y == NONE)
            return;
        x = way ? 0 : 0x1B;
        vx = way ? 0x1F : 0xE1;
    }
    w->room = room;
    body_new(n, KIND(w), x, y);
    bodies[n].vx = vx;
    bodies[n].vy = vy;
    live_add(KIND(w), n, s);
}

/* One who is not in this room. */
static void roam_one(uint8_t s)
{
    soul_t *w = &souls[s];
    uint8_t r, room = game.room, to;

    if ((KIND(w) & 3) < 2) {        /* Dan and the Mekon come from above */
        to = TAB(KIND(w) & 3 ? 0xF885 : 0xF883);
        if (random8() == 1 && souls[1].room < to)
            come_in(s, w->room + 0x20, 2);
        return;
    }
    if (w->room == room)
        return;
    r = random8();
    if (r < 2)
        return;
    if (r < 4)
        come_in(s, w->room + 0x20, 2);
    else if (r < 6)
        come_in(s, w->room + 1, 1);
    else if (r < 9)
        come_in(s, w->room - 1, 0);
    else {
        to = w->room;
        if (to == room || to == (uint8_t)(room + 1) || to == (uint8_t)(room - 1) || to == (uint8_t)(room - 0x20)
            || to == (uint8_t)(room + 0x20))
            return;
        to = room + 0x20 - (random8() & 0x3F);
        if (to == NONE)
            return;
        w->room = to;
        if (to == room) {
            to = (random8() & 0x1F) + room;
            if (to != NONE)
                w->room = to;
        }
    }
}

/* He goes after somebody, and fires when he is on the right side. */
static void hunt(uint8_t n, const body_t *prey)
{
    body_t *b = &bodies[n];
    uint8_t keys = 0;

    if (b->x == NONE)
        return;
    if (prey->y != b->y)
        keys = prey->y < b->y ? K_UP : K_DOWN;
    if (prey->x < b->x) {
        keys |= K_LEFT;
        if (b->dir < 4)
            shoot(b);
    } else if (prey->x != b->x) {
        keys |= K_RIGHT;
        if (b->dir >= 7)
            shoot(b);
    }
    leave = 0;
    keys = up_down(b, keys);
    if (!leave)
        left_right(b, keys);
    if (leave)
        gone(n);
}

static void think(uint8_t kind, uint8_t n)
{
    body_t *b = &bodies[n];
    const live_t *l;
    uint8_t one, two, r, keys;

    /* whom he looks for: two kinds */
    one = kind == 0 ? 1 : kind == 3 ? (game.suit ? 1 : 0) : 0;
    two = kind == 0 || kind == 3 ? 2 : 3;
    for (l = live; l->kind != NONE; ++l)
        if (l->kind == one || l->kind == two)
            break;
    if (l->kind != NONE && !(b->flags & F_BORED)) {
        if (random8() != 1) {
            hunt(n, &bodies[l->body]);
            return;
        }
        b->flags |= F_BORED;
    }
    r = random8() < 0x14;
    for (;;) {
        if (r) {
            b->flags &= (uint8_t)~F_BORED;
            b->whim = random8() & 3;
        }
        keys = 0;
        if ((b->whim & 3) == 1) {
            r = b->x < 5 || random8() < 0x14;
            keys = K_LEFT;
        } else if ((b->whim & 3) == 2) {
            r = b->x >= 0x19 || random8() < 0x14;
            keys = K_RIGHT;
        } else
            break;
        if (!r)
            break;
    }
    leave = 0;
    keys = up_down(b, keys);
    left_right(b, keys);
    if (leave)
        gone(n);
}

static void others(void)
{
    uint8_t i;

    for (i = 1; live[i].kind != NONE; ++i)      /* one who goes makes the next one wait */
        think(live[i].kind & 3, live[i].body);
    for (i = 5; i; --i) {
        roam_one(roam);
        if (++roam == SOULS || souls[roam].room == NONE)
            roam = 0;
    }
}

/* --- the player ------------------------------------------------------------*/

static void take_away(uint16_t c)
{
    tile[c] = tile[c + 1] = tile[c + 32] = tile[c + 33] = 0;
    show(c, 0);
    show(c + 1, 0);
    show(c + 32, 0);
    show(c + 33, 0);
    flag[c] &= 0xFC;
    flag[c - 1] &= 0xF9;
    flag[c - 2] &= 0xF3;
    flag[c - 3] &= 0xF7;
    flag[c + 1] &= 0xFE;
    c += 32;
    flag[c] &= 0xFC;
    flag[c - 1] &= 0xF9;
    flag[c - 2] &= 0xF3;
    flag[c - 3] &= 0xF7;
    flag[c + 1] &= 0xFE;
}

static void pick_up(void)
{
    uint16_t c = bodies[live[0].body].cell + 0x60;
    uint8_t n, block;
    uint16_t text = 0;

    for (n = 4; ; ++c) {
        switch (tile[c]) {
        case 0xA9:
            block = 0x19;
            game.got_card = NONE;
            break;
        case 0x82:
            block = 0x0B;
            game.no_magnets = NONE;
            break;
        case 0x80:
            block = 0x24;
            souls[0].life |= 0xF8;
            text = 0xFBC4;
            break;
        case 0xC0:
            block = 0x26;
            game.gun = 1;
            text = 0xFAF2;
            break;
        case 0x42:
            block = 0x13;
            if (game.mode)
                souls[0].life |= 0xF8;
            else {
                game.suit = 0;
                suit_on();
            }
            break;
        default:
            if (--n)
                continue;
            return;
        }
        break;
    }
    swap(game.room, block, 0x2B);
    if (text)
        message(text);
    take_away(c);
}

static uint8_t player(uint8_t keys)
{
    body_t *b = &bodies[0];
    soul_t *s;

    if (keys)
        idle = 0;
    ++idle;
    if (idle >= 0x100 && (uint8_t)idle >= 10) {     /* he looks round, then at you */
        if ((uint8_t)idle < 0x19) {
            if (b->dir != 15)
                b->dir = b->dir ? b->dir - 1 : 15;
        } else if ((uint8_t)idle == 0x32) {
            b->dir = 0;
            idle = (random8() & 7) + 1;
        }
    }
    struck = NONE;
    leave = 0;
    if (!game.dead) {
        keys = up_down(b, keys);
        left_right(b, keys);
    }
    if (keys & K_DOWN)
        pick_up();
    if (keys & K_FIRE)
        shoot(b);
    if (struck != NONE && struck != (game.mode ? 0 : 0x2F))
        score_add(0xF7E7);
    if (!leave)
        return E_NONE;
    s = &souls[live[0].soul];
    switch (leave) {
    case 1:
        game.enter_x = b->x;
        game.enter_y = 0x87;
        game.room -= 0x20;
        break;
    case 2:
        game.enter_x = b->x;
        game.enter_y = 0;
        game.room += 0x20;
        break;
    case 3:
        game.enter_y = b->y;
        game.enter_x = 0x1C;
        --game.room;
        break;
    default:
        game.enter_y = b->y;
        game.enter_x = 0;
        ++game.room;
    }
    s->room = game.room;
    return E_ROOM;
}

/* Which figure everybody has now. */
static void figures(void)
{
    uint8_t n, f;
    body_t *b = bodies;

    for (n = 0; n != BODIES; ++n, ++b) {
        if (b->dir & 0x80) {
            f = TAB(b->script);
            if (f != 0xFF) {
                ++b->script;
                b->figure = f & 0x40 ? f & 0x3F : b->base + f;
                continue;
            }
            b->dir &= 0x7F;
            if (b->flags & F_DYING) {
                if (game.dead == NONE)
                    game.dead = 100;
                else {
                    leave = 2;
                    gone(n);
                }
            }
        }
        b->figure = b->base + b->dir;
    }
}

static void touch(void)
{
    const body_t *p = &bodies[0], *b = p;
    uint8_t n;

    if (p->x == NONE)
        return;
    for (n = 1; n != BODIES; ++n) {
        ++b;
        if (b->x == NONE || (uint8_t)(b->x + 3) < p->x || (uint8_t)(b->x - 4) >= p->x)
            continue;
        if ((uint8_t)(b->y + 25) < p->y || (uint8_t)(b->y - 25) >= p->y)
            continue;
        if (b->base == (game.mode ? 0 : 0x2F) || random8() < 0xF0)
            continue;
        hurt(0, &souls[0]);
        return;
    }
}

/* --- floors that do something ----------------------------------------------*/

static void floors(void)
{
    uint8_t n, x, t;
    uint16_t c;
    body_t *b = bodies;

    for (n = 0; n != BODIES; ++n, ++b) {
        if (b->x == NONE)
            goto woken;
        b->flags &= (uint8_t)~F_PUSH;
        c = b->cell + 0x81;
        if (!(flag[c] & OTHER)) {
            t = tile[c];
            if (t != 0xF9 && t != 0xDD)
                t = tile[c + 1];
            if (t == 0xF9 || t == 0xDD) {       /* a belt */
                b->vx = t == 0xF9 ? 0xE2 : 0x1E;
                goto woken;
            }
        }
        if (solid4(b->cell + 0x40)) {
            b->vy = 7;
            b->flags |= F_PUSH;
            goto woken;
        }
        x = b->x;
        if (game.no_magnets == NONE)
            goto woken;
        if (magnet) {
            if (x == magnet)
                b->vy = -7;
            else if (magnet_kind == 0xF0) {
                if (x == (uint8_t)(magnet + 1)) {
                    if (!(b->vx & 0x80) || ((uint8_t)-b->vx & 31) < 25)
                        b->vx -= 8;
                } else if (x == (uint8_t)(magnet - 1)) {
                    if (b->vx & 0x80 || (b->vx & 31) < 25)
                        b->vx += 8;
                }
            }
        } else if (magnet2 && (uint8_t)(x - magnet2 + 1) < 3) {
            if (random8() < 0xC8)
                b->vy = 7;
            b->vx = 0;
        }
woken:
        if (crusher.end && b->y >= 0x48 && !(b->flags & F_SEEN)) {
            b->flags |= F_SEEN;
            crusher.delay = 20;
        }
    }
}

/* --- the crusher -----------------------------------------------------------*/

static void crusher_go(void)
{
    crusher.at = (crusher.end + 2) & 0x7F;
    crusher.cell = crusher.home;
    crusher.drawn += 2;
}

/* A picture of set A with `w` cells to a row, that ends with a 0. */
static void machine(uint16_t a, uint16_t to, uint16_t flags_at)
{
    uint8_t x, t;

    for (;;) {
        for (x = 0; x != 5; ++x) {
            t = TAB(a++);
            if (!t)
                return;
            if (!(flag[flags_at + x] & WINDOW))
                show(to + x, t);
        }
        to += 32;
        flags_at += 32;
    }
}

static void crusher_beat(void)
{
    uint8_t n;
    body_t *b;

    if (game.room == 0x14 || !crusher.at)
        return;
    if (crusher.at & 0x80) {        /* home again */
        if (++crusher.at == crusher.end)
            crusher.at = 0;
        ++crusher.drawn;
        ++crusher.cell;
        machine(0xF9DE, crusher.drawn, crusher.cell);
        return;
    }
    --crusher.at;
    --crusher.drawn;
    --crusher.cell;
    if (flag[crusher.cell] & SOLID && crusher.at != ((crusher.end + 1) & 0x7F)) {
        crusher.at = (crusher.at | 0x80) + 1;
        ++crusher.drawn;
        ++crusher.cell;
        machine(0xF9DE, crusher.drawn, crusher.cell);
        return;
    }
    machine(0xF9C1, crusher.drawn, crusher.cell);
    if (!crusher.at)
        return;
    for (n = 0, b = bodies; n != BODIES; ++n, ++b) {
        if (b->x == NONE || (uint8_t)(crusher.at - b->x) > 3 || b->y < 0x48 || b->y >= 0x80)
            continue;
        b->x = NONE;                /* he stays in the list: a fault of the original */
        if (!n)
            game.dead = 100;
    }
}

/* --- the pulses in the shafts, and what blows up ---------------------------*/

static void drops_beat(void)
{
    uint8_t n, at, x, t;
    uint16_t c, a;

    for (n = 0; n != n_drops; ++n) {
        at = ++drop_at[n];
        if (at <= (game.room & 0xE0) || at > (game.room | 0x1F))
            continue;
        at &= 31;
        if (at >= 20)
            continue;
        c = (uint16_t)at * 32 + drops[n];
        a = 0xF9FC;
        for (;;) {
            if (++at >= 20)
                break;
            for (x = 0; x != 4; ++x) {
                t = TAB(a++);
                if (!t)
                    goto next;
                if (!(flag[c + x] & WINDOW))
                    show(c + 1 + x, SET_B | t);
            }
            c += 32;
        }
next:   ;
    }
}

static void blasts_beat(void)
{
    uint8_t n, k, x;
    uint16_t c, a;

    for (n = 0; n != n_blasts; ++n) {
        k = blasts[n].left;
        if (!k)
            continue;
        --blasts[n].left;
        a = 0xFA19 + k * 3;
        c = blasts[n].cell;
        for (k = 4; k; --k) {
            for (x = 0; x != 3; ++x)
                show_here(c + x, TAB(a++));
            c += 32;
        }
    }
}

/* --- doors -----------------------------------------------------------------*/

static void door_open(uint16_t c)
{
    uint8_t n;
    door_t *d = doors, *other = doors + 1;

    for (n = 20; ; c += 32) {
        if (!(flag[c] & OTHER))
            return;
        if (tile[c] == 0xA8)
            break;
        if (!--n)
            return;
    }
    if (d->cell != NO_CELL) {
        d = other;
        other = doors;
        if (d->cell != NO_CELL)
            return;
    }
    if (other->cell != NO_CELL && !((other->cell ^ c) & 31))
        return;
    d->cell = c;
}

static void door_show(uint16_t c, const uint8_t *t)
{
    uint8_t n;

    for (n = 0; n != 6; ++n) {
        if (n == 3)
            c += 29;
        if (!(flag[c] & WINDOW))
            show_here(c, *t);
        ++c;
        ++t;
    }
}

static void door_beat(door_t *d)
{
    uint16_t c = d->cell, p;
    uint8_t n, lo;

    if (c == NO_CELL)
        return;
    if (d->state != 0xFF) {         /* up, a row a pass */
        c -= 32;
        if (tile[c] == 0x68) {
            d->state = 0xFF;
            d->time = 30;
            return;
        }
        d->cell = c;
        for (n = 0, p = c + 32; n != 3; ++n, ++p) {
            tile[p] = 0;
            flag[p] &= (uint8_t)~(SOLID | 1);
            flag[p - 1] &= (uint8_t)~2;
            flag[p - 2] &= (uint8_t)~4;
            flag[p - 3] &= (uint8_t)~8;
        }
        door_show(c, door_tiles);
        return;
    }
    if (d->time) {
        --d->time;
        return;
    }
    c += 32;
    p = c - 35;
    lo = (uint8_t)p;
    for (n = 0; n != BODIES; ++n) {
        if (bodies[n].x == NONE || (uint8_t)(bodies[n].cell >> 8) != (uint8_t)(p >> 8))
            continue;
        if ((uint8_t)bodies[n].cell >= lo && (uint8_t)bodies[n].cell < (uint8_t)(lo + 6)) {
            d->cell = c;            /* somebody is in the way: up again */
            d->state = 0;
            d->time = 1;
            return;
        }
    }
    if (tile[c] > 1 || c >= 22 * 32) {
        d->cell = NO_CELL;
        d->state = 0;
        return;
    }
    d->cell = c;
    c -= 32;
    for (n = 0, p = c; n != 6; ++n, ++p) {
        if (n == 3)
            p += 29;
        flag[p] |= SOLID | OTHER | 1;
        flag[p - 1] |= 2;
        flag[p - 2] |= 4;
        flag[p - 3] |= 8;
        tile[p] = door_tiles[6 + n];
    }
    door_show(c, door_tiles + 6);
}

/* --- guns in the walls -----------------------------------------------------*/

static void turrets_beat(void)
{
    uint8_t n;
    turret_t *t = turrets;

    for (n = 2; n; --n, ++t)
        if (random8() < 0x32 && t->cell != NO_CELL)
            shot_new(t->left, t->x, t->y + (chance() & 1), t->cell);
}

/* --- panels, and the generator ---------------------------------------------*/

static void panel_dan(void)
{
    uint16_t a, c;

    show_flash();
    for (a = 0xF941; TAB(a); a += 2)
        for (c = 0x21; c != 0x25E; ++c)
            if (tile[c] == TAB(a) && !(flag[c] & OTHER)) {
                tile[c] = TAB(a + 1);
                show_here(c, tile[c]);
                game.clock_on = NONE;
            }
    find_movers();
    score_add(0xF7EB);
    swap(game.room, 0x02, 0x2C);
    swap(game.room, 0x04, 0x0C);
    --game.panels;
    message(0xFAD2);
}

static void panel_mekon(void)
{
    uint16_t c, k;

    n_blasts = 0;
    for (c = 0; c != 0x1DF; ++c) {
        if (tile[c] != 0x17 || flag[c] & OTHER)
            continue;
        tile[c] = 0x1A;
        tile[c + 0x21] = 0x3A;
        for (k = 0; k != 0x1DF; ++k)
            if (tile[k] == 0x5C && !(flag[k] & OTHER))
                tile[k] = 0xA5;
        tile[c + 0x41] = 0xDF;
        tile[c + 0x46] = 0xA6;
        if (n_blasts != 4) {
            blasts[n_blasts].cell = c;
            blasts[n_blasts++].left = 5;
        }
    }
    swap(game.room, 0x02, 0x41);
    swap(game.room, 0x04, 0x29);
    --game.panels;
    message(0xFA3F);
    find_movers();
}

static void generator(void)
{
    uint16_t a, at, len;

    if (game.field_off)
        return;
    game.field_off = 0xFF;
    message(0xFA98);
    show_flash();
    target = 0;
    for (a = 0xFC35; TAB(a) != 0xFF; ++a)
        for (at = record(rooms_at, TAB(a), &len); len; len -= 3, at += 3)
            if (ORIG(at) == 0x05) {
                ORIG(at) = 0x38;
                ORIG(at + 2) &= 0x7F;
            }
}

/* The Mekon frees a super Treen from the panel in front of him. */
static void mekon_works(void)
{
    static const uint8_t near[4] = { 0x1F, 0x20, 0x3E, 0x3F };
    uint8_t n;
    uint16_t c;
    body_t *b = &bodies[0];

    if (target == 1 || target == 0x88 || target == 0x8A)
        return;
    target = 0;
    if (jump_wait) {
        if (!--jump_wait) {
            target = 0x5C;
            return;
        }
    }
    for (n = 0; ; ++n) {
        if (n == 4)
            return;
        c = b->cell + near[n];
        if (tile[c] == 0x5C)
            break;
    }
    if (flag[c] & OTHER || b->dir >= 4)
        return;
    jump_wait = 5;
    script_start(b, 4);
    b->path = PATH_LAND;
    bob(b);
}

static void charger(void)
{
    uint8_t n;
    uint16_t c = bodies[0].cell + 1;

    if (bodies[0].x == NONE)
        return;
    for (n = 2; n; --n, ++c)
        if (!(flag[c] & OTHER) && tile[c] == 0xF1) {
            if (souls[0].life < 0xF8)
                souls[0].life += 8;
            return;
        }
}

/* --- the clock -------------------------------------------------------------*/

static uint8_t clock_beat(void)
{
    uint8_t *d = game.clock, n;

    if (game.clock_on != NONE)
        return E_NONE;
    n = game.tick - 1;
    game.tick = n;
    if (n)
        return E_NONE;
    n = (d[3] - '0') * 10 + d[2] - '0';
    game.tick = (n >> 1) + 1;       /* slower at first */
    for (n = 0; n != 5; ++n)
        if (d[n] != '0')
            break;
    if (n == 5)
        return E_TIME;
    for (n = 0; ; ++n) {
        if (--d[n] != '0' - 1)
            break;
        d[n] = n & 1 ? '5' : '9';
        if (n == 4)
            break;
    }
    return E_NONE;
}

/* --- a pass ----------------------------------------------------------------*/

static uint8_t run_step(uint8_t keys)
{
    uint8_t n, e;

    if (step == 0) {
        others();
        target = 0;
        if (player(keys))
            return E_ROOM;
        figures();
        touch();
        if (crusher.delay && !--crusher.delay && crusher.end) {
            message(0xFA7D);
            crusher_go();
        }
        if (game.dead == 100)
            return E_DEAD;
        body_draw(&bodies[0]);
        crusher_beat();
        drops_beat();
        shots_beat();
        e = clock_beat();
        if (e)
            return e;
        floors();
        turrets_beat();
        souls[1].life |= 0xF8;      /* number 1 never dies */
        if (game.goal == game.room && bodies[0].x >= 15 && doors_still())
            for (n = 50; n; --n) {  /* he waits for the end: the clock runs */
                e = clock_beat();
                if (e)
                    return e;
            }
        step = 1;
        return E_NONE;
    }
    if (step == 1) {
        if (game.score[4] == game.extra_at) {
            game.extra_at = game.extra_at == '5' ? '0' : '5';
            if (game.lives != 6)
                ++game.lives;
        }
        body_draw(&bodies[1]);
        crusher_beat();
        movers_beat();
        drops_beat();
        step = 2;
        return clock_beat();
    }
    step = 0;
    body_draw(&bodies[2]);
    if (game.mode == 1)
        mekon_works();
    if (target == 0x5C) {
        if (game.mode == 1)
            panel_mekon();
        else
            panel_dan();
    } else if (target == 1)
        generator();
    else if (target == 0x88)
        door_open(target_cell);
    else if (target == 0x8A)
        door_open(target_cell - 2);
    charger();
    crusher_beat();
    blasts_beat();
    drops_beat();
    windows_beat();
    door_beat(&doors[0]);
    door_beat(&doors[1]);
    return E_NONE;
}

static uint16_t rules_do(uint8_t what, uint16_t n)
{
    switch (what) {
    case R_STEP:
        return run_step((uint8_t)n);
    case R_BEAT:
        crusher_beat();
        break;
    case R_LOW:
        windows[0].there = 0;
        /* fall through */
    case R_MESSAGE:
        return message(n);
    case R_CLEAR:
        windows[0].time = windows[1].time = 1;
        windows_beat();
        break;
    case R_SHIP_BEAT:
        movers_beat();
        break;
    case R_WELCOME:
        if (!game.message)
            break;
        message(game.message);
        game.message = 0;
        idle = 0;
        break;
    case R_TOP_TEXT:
        message_at(0xFBD7, 0x106);
    }
    return 0;
}

#ifdef HOST
uint16_t rules_play(uint8_t what, uint16_t n)
{
    return rules_do(what, n);
}
#else
void *rules_run(void *request)
{
    const request_t *q = request;

    return (void *)rules_do(q->what, q->n);
}
#endif
