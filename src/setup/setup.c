/* The rules between two rooms: a new game, a level, a room with those who are in it. */
#ifndef HOST
/* The search of zsdcc is as deep here in a release as in a debug build: the deepest one takes
 * very long, and with this both builds have the same code. */
#pragma max_allocs_per_node 3000
#endif
#include <stdint.h>
#include "rules/shared.h"
#include "game/ways.h"

/* --- to build a room -------------------------------------------------------*/

static void block(uint8_t n, uint16_t pos)
{
    uint16_t len, at = record(0x6500, n, &len), cell = pos & 0x3FF;
    const uint8_t *p = ORIG_PTR(at);
    uint8_t t, run, bits = (uint8_t)(pos >> 8) & (SOLID | OTHER);

    while (len && cell < 768) {
        t = *p++;
        --len;
        if (!t) {
            cell += *p++;
            --len;
            continue;
        }
        run = 1;
        if (t == 5) {
            t = p[0];
            run = p[1];
            p += 2;
            len -= 2;
        }
        do {
            if (cell < 768) {
                tile[cell] = t;
                flag[cell] = (flag[cell] & (uint8_t)~OTHER) | bits;
            }
            ++cell;
        } while (--run);
    }
}

static void lay(uint8_t room)
{
    uint16_t len, at = record(rooms_at, room, &len), pos;

    for (; len; len -= 3, at += 3) {
        pos = ORIG(at + 1) | (uint16_t)ORIG(at + 2) << 8;
        if (ORIG(at) == 0xFF)       /* all of another room */
            lay((uint8_t)pos);
        else
            block(ORIG(at), pos);
    }
    if (!in_menu)
        block(0, 0);
    finish();
}

/* A place on a floor in column x for somebody of 4 cells by 4. */
static uint8_t place_on_floor(uint8_t *x, uint8_t *y)
{
    uint16_t c = 32 + *x;
    uint8_t line, r;

    for (line = 8; line != 0x80; line += 8, c += 32)
        if (!(solid8(c) | solid8(c + 64)) && solid4(c + 128)) {
            *y = line - 4;
            return line - 4 < 0xC0;
        }
    do {                            /* else any place that is free */
        do {
            r = random8();
            c = (uint16_t)(r & 1) << 8 | r;
        } while (solid8(c) || solid8(c + 64));
        *x = c & 31;
        line = (uint8_t)(c >> 2);
    } while (line < 10 || !*x || *x >= 0x1A);
    *y = line - 4;
    return *y < 0xC0;
}

static void people_in(void)
{
    uint8_t s, n = 0, kind, x, y;

    n_here = 0;
    for (s = 0; s != BODIES; ++s)
        bodies[s].x = NONE;
    live[0].kind = NONE;
    for (s = 0; s != SOULS && n != BODIES; ++s) {
        if (souls[s].room == NONE)
            break;
        if (souls[s].room != game.room)
            continue;
        kind = KIND(&souls[s]);
        if (kind == game.mode) {
            x = game.enter_x;
            y = game.enter_y;
        } else {
            x = (random8() + 1) & 31;
            if (x >= 0x1A)
                x = 15;
            if (!place_on_floor(&x, &y))
                continue;
        }
        live_add(kind, n, s);
        body_new(n, kind, x, y);
        ++n;
    }
}

/* The first cell with this tile from row 1 on, with the original's limit, or 0. */
static uint16_t find_tile(uint8_t t)
{
    uint16_t c;

    for (c = 0x21; c != 0x25E; ++c)
        if (tile[c] == t)
            return c;
    return 0;
}

static void crusher_find(void)
{
    uint8_t x;
    uint16_t c;

    crusher.at = crusher.end = crusher.delay = 0;
    magnet = magnet2 = 0;
    for (x = 1; x != 30; ++x)
        if (tile[320 + x] == 0x48) {
            crusher.cell = crusher.home = crusher.drawn = 320 + x;
            crusher.at = x;
            crusher.end = (x - 2) | 0x80;
            break;
        }
    c = find_tile(0xFE);
    if (c) {
        magnet_kind = tile[c + 1];
        magnet = (c & 31) + 1;
    }
    c = find_tile(0xFF);
    if (c) {
        magnet_kind = tile[c + 1];
        magnet2 = (c & 31) + 1;
    }
}

static void drops_find(void)
{
    uint8_t x;

    n_drops = 0;
    for (x = 1; x != 25; ++x)
        if (tile[32 + x] == 0x12 && n_drops != 2)
            drops[n_drops++] = x;
}

/* The cell after the next tile t that has a mark: the cell after it is from set B. */
static uint16_t marked(uint8_t t)
{
    uint16_t c;

    for (c = 0; c != 0x240; ++c)
        if (tile[c] == t && flag[c + 1] & OTHER)
            return c + 1;
    return 0;
}

static void turrets_find(void)
{
    uint16_t c;
    uint8_t left;
    turret_t *t;

    turrets[0].cell = turrets[1].cell = NO_CELL;
    for (;;) {
        left = 1;
        c = marked(0x8D);
        if (!c || tile[c] != 0x8E) {
            left = 0;
            c = marked(0x93);
            if (!c)
                return;
        }
        flag[c] &= (uint8_t)~OTHER;
        c -= 2;
        t = turrets;
        if (t->cell != NO_CELL && (++t)->cell != NO_CELL)
            continue;
        t->cell = c;
        t->x = (uint8_t)(c & 31) - 1;
        t->y = (uint8_t)(c >> 2) & 0xF8;
        t->left = left;
    }
}

static void enter(void)
{
    uint16_t c;

    in_menu = 0;
    doors[0].cell = doors[1].cell = NO_CELL;
    doors[0].state = doors[1].state = 0;
    if (game.room == 0xD1) {        /* a room that is not there: home */
        game.enter_x = 14;
        game.enter_y = 20;
        souls[0].room = game.room = 0xF3;
    }
    all_new = 1;
    n_changed = 0;
    memset(tile, 0, 768);
    memset(flag, 0, 768);
    lay(game.room);
    for (c = 0; c != CELLS; ++c)
        show_here(c, tile[c]);
    find_movers();
    for (c = 0; c != SHOTS; ++c)
        shots[c].row = 0;
    n_beams = 0;
    people_in();
    suit_on();
    windows[0].there = windows[1].there = NONE;
    crusher_find();
    drops_find();
    turrets_find();
    n_blasts = 0;
    step = 0;
}

/* --- a game, a level, a life ------------------------------------------------*/

/* The lists of the rooms as they were, with what this level needs. */
static uint8_t level(void)
{
    uint16_t a, at, len;
    uint8_t n;

    for (n = 0; n != 0xFF; ++n)
        for (at = record(rooms_at, n, &len); len; len -= 3, at += 3)
            switch (ORIG(at)) {
            case 0x2C:
            case 0x41:
                ORIG(at) = 0x02;
                break;
            case 0x0C:
            case 0x29:
                ORIG(at) = 0x04;
                break;
            case 0x38:
                ORIG(at) = 0x05;
                ORIG(at + 2) |= 0x80;
            }
    for (a = 0xF887; TAB(a) != 0xFF; a += 2)
        swap(TAB(a), 0x2B, TAB(a + 1));
    a = 0xFC04 + game.level * 8;
    if (TAB(a) == 0xFF)
        return 0;
    game.panels = TAB(a);
    for (n = 0; n != 5; ++n)
        game.clock[n] = TAB(a + 1 + n);
    game.goal = TAB(a + 6);
    game.next_room = TAB(a + 7);
    game.clock_on = game.mode ? NONE : 0;
    game.no_magnets = 0;
    game.field_off = 0;
    return 1;
}

static void new_game(uint8_t mode)
{
    uint16_t a, len;
    uint8_t n, k;

    game.mode = mode;
    game.enter_x = 14;
    game.enter_y = 20;
    game.got_card = 0;
    game.level = 0;
    game.suit = NONE;
    game.gun = 2;
    game.dead = 0;
    game.lives = 6;
    game.room = 0xF3;
    game.extra_at = '5';
    memset(bodies, 0, sizeof bodies);
    jump_wait = 0;
    k = mode;
    for (n = 0; n != 4; ++n) {      /* the player first, then the other three */
        a = 0xF872 + k * 2;
        souls[n].room = TAB(a);
        souls[n].life = TAB(a + 1);
        if (TAB(0xF872 + ++k * 2) == 0xFF)
            k = 0;
    }
    for (; n != SOULS; ++n) {
        souls[n].room = random8() & 0x7F;
        souls[n].life = (random8() & 1) + 2;
    }
    souls[SOULS].room = NONE;
    roam = 0;
    memset(game.score, '0', 8);
    a = record(0x6500, 0xFF, &len);
    rooms_at = a + len + 1;
    level();
    game.message = mode ? 0xFABC : 0xFA87;
}

static uint8_t life_lost(void)
{
    uint16_t a = 0xFC25 + game.level * 4;

    game.dead = 0;
    game.room = TAB(a);
    game.enter_x = TAB(a + 1);
    game.enter_y = TAB(a + 2);
    if (!--game.lives)
        return 0;
    souls[0].life |= 0xF8;
    souls[0].room = game.room;
    return 1;
}

/* The clock is at zero. Did he do it, and is he out? */
static uint8_t next_level(void)
{
    uint8_t x = 15;

    if (game.panels)
        return 0;
    if (game.room == 0xAD) {        /* the last one: with the card, and as a Treen */
        x = 8;
        if (game.got_card != NONE)
            return 0;
        if (game.mode != 1 && game.suit)
            return 0;
    }
    if (bodies[0].x < x || !doors_still() || game.room != game.goal)
        return 0;
    game.room = souls[0].room = game.next_room;
    ++game.level;
    game.enter_x = 18;
    game.enter_y = bodies[0].y;
    game.message = 0xFB86;
    return 1;
}

/* --- the menus -------------------------------------------------------------*/

/* Room n for the menus, which have no stars of their own. */
static void menu_room(uint8_t n)
{
    uint16_t len, a = record(0x6500, 0xFF, &len);

    rooms_at = a + len + 1;
    in_menu = 1;
    memset(tile, 0, 768);
    memset(flag, 0, 768);
    lay(n);
}

static void ship(uint8_t in_pieces)
{
    uint16_t c;

    all_new = 1;
    menu_room(0x40);
    if (in_pieces)
        block(0xF5, 0x91);
    memset(flag, 0, 768);
    for (c = 0; c != 768; ++c)
        show(c, SET_C | tile[c]);
    find_movers();
    windows[0].there = windows[1].there = NONE;
}

static void panel(void)
{
    uint16_t c;

    all_new = 1;
    block(0xF7, 0x260);
    for (c = CELLS; c != 768; ++c)
        show(c, SET_C | tile[c]);
}

/* The top score is a text of the menu too, in block 0xFD after a 'd'. */
static uint8_t record_new(void)
{
    uint8_t n = 7;
    uint16_t a, len;

    while (game.score[n] == TAB(0xF7D8 + n))
        if (!n--)
            return 0;
    if (game.score[n] < TAB(0xF7D8 + n))
        return 0;
    for (a = record(0x6500, 0xFD, &len); ORIG(a) != 'd'; ++a)
        ;
    for (n = 8; n; --n)
        ORIG(++a) = TAB(0xF7D7 + n) = game.score[n - 1];
    all_new = 1;
    in_menu = 1;
    memset(tile, 0, 768);
    memset(flag, 0, 768);
    for (a = 0; a != 768; ++a)
        show(a, SET_C);
    n_movers = 0;
    windows[0].there = windows[1].there = NONE;
    return 1;
}

static uint16_t setup_do(uint8_t what, uint16_t n)
{
    switch (what) {
    case R_NEW_GAME:
        new_game((uint8_t)n);
        break;
    case R_ENTER:
        enter();
        break;
    case R_LIFE_LOST:
        return life_lost();
    case R_LEVEL:
        return level();
    case R_NEXT_LEVEL:
        return next_level();
    case R_RECORD:
        return record_new();
    case R_PANEL:
        panel();
        break;
    case R_SHIP:
        ship((uint8_t)n);
        break;
    case R_PAGES:
        menu_room((uint8_t)n);
    }
    return 0;
}

#ifdef HOST
uint16_t rules_setup(uint8_t what, uint16_t n)
{
    return setup_do(what, n);
}
#else
void *setup_run(void *request)
{
    const request_t *q = request;

    return (void *)setup_do(q->what, q->n);
}
#endif
