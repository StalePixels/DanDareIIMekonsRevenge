/* Plays the rules beside the original's own code, with the same keys and random
 * numbers, and compares the state after each pass.
 *
 *     compare MEMORY PASSES SEED [ROOM]     test/rules/rules.py runs many of them */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "z80.h"
#undef B
#undef C
#undef D
#undef E
#undef H
#undef L
#undef F
#undef A
#include "rules/rules.h"

uint8_t memory[65536];
const uint8_t *in_tile(void), *in_flag(void), *in_lit(void);
const live_t *in_live(void);
void in_start(void);
void in_list(char *to);

static uint8_t keys;
static uint32_t rs = 1, cs[2] = { 77, 77 };
static uint32_t rnd(void) { rs = rs * 1103515245 + 12345; return rs >> 16 & 0x7FFF; }
static uint8_t next_chance(int n) { cs[n] = cs[n] * 1103515245 + 12345; return cs[n] >> 16 & 127; }
uint8_t chance(void) { return next_chance(0); }
void show_flash(void) {}
static u8 read_r(void) { return Z.pc == 0xF5D9 ? next_chance(1) : 0; }
static void write_r(u8 v) { (void)v; }
static u8 port_in(u16 p)
{
    uint8_t v = 0xFF;
    if (p == 0xEFFE) {              /* 9 up, 8 down, 6 left, 7 right, 0 fire */
        if (keys & K_UP) v &= ~2;
        if (keys & K_DOWN) v &= ~4;
        if (keys & K_LEFT) v &= ~16;
        if (keys & K_RIGHT) v &= ~8;
        if (keys & K_FIRE) v &= ~1;
    }
    return v;
}

static u16 until(const u16 *stop)
{
    long n;
    const u16 *s;

    for (n = 0; n < 60000000; ++n) {
        step1();
        Z.halted = 0;
        for (s = stop; *s; ++s)
            if (Z.pc == *s)
                return *s;
    }
    printf("the original hangs at %04x\n", Z.pc);
    exit(2);
}

static int bad, passes, room_now;
static unsigned hist[32];
static void differ(const char *what, int at, int his, int ours)
{
    int i;
    if (bad++ < 12)
        printf("pass %d room %02x: %s %d: the original %d (%02x), ours %d (%02x)\n", passes, room_now, what, at, his, his & 65535, ours, ours & 65535);
    if (bad == 1) {
        printf(" keys before:");
        for (i = 12; i; --i) printf(" %02x", hist[(passes - i) & 31]);
        printf("\n");
    }
}
#define SAME(what, at, his, ours) do { int h_ = (his), o_ = (ours); if (h_ != o_) differ(what, at, h_, o_); } while (0)

static void look(void)
{
    int i, y, x;
    const u8 *o;
    char t[400];

    SAME("room", 0, M[0xF786], game.room);
    SAME("seed", 0, rd16(0xF790), game.seed);
    for (i = 0; i < BODIES; ++i) {
        const body_t *b = &bodies[i];
        o = M + 0x6100 + 32 * i;
        SAME("x of", i, o[0], b->x);
        SAME("dir of", i, o[0x0F], b->dir);
        SAME("reload of", i, o[0x17], b->reload);
        SAME("vx of", i, o[0x0E], b->vx);
        if (o[0] == 0xFF || b->x == 0xFF) continue;
        SAME("y of", i, o[1], b->y);
        SAME("cell of", i, o[2] | o[3] << 8, b->cell);
        SAME("vy of", i, (int8_t)o[0x0C], b->vy);
        SAME("path of", i, o[0x10] | o[0x11] << 8, b->path);
        SAME("base of", i, o[0x13], b->base);
        SAME("whim of", i, o[0x18], b->whim);
        SAME("flags of", i, o[0x19], b->flags);
        if (o[4] | o[5]) SAME("figure of", i, ((o[4] | o[5] << 8) - 0xB300) / 96, b->figure);
    }
    for (i = 0; i < CELLS; ++i) {
        SAME("tile", i, M[0x5B00 + i], in_tile()[i]);
        SAME("flag", i, M[0x5E00 + i], in_flag()[i]);
    }
    for (y = 0; y < ROWS * 8; ++y)
        for (x = 0; x < 32; ++x)
            SAME("lit", y * 256 + x, M[0x4000 | (y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2 | x], in_lit()[y * 32 + x]);
    for (i = 0; i < SOULS; ++i) {
        SAME("room of soul", i, M[0x6200 + 3 * i], souls[i].room);
        SAME("life of soul", i, M[0x6201 + 3 * i], souls[i].life);
    }
    for (i = 0; i < 8; ++i) SAME("score", i, M[0xF7D0 + i], game.score[i]);
    for (i = 0; i < 5; ++i) SAME("clock", i, M[0xF7CA + i], game.clock[i]);
    SAME("tick", 0, M[0xF7E6], game.tick);
    SAME("lives", 0, M[0xFC52], game.lives);
    SAME("dead", 0, M[0xF79C], game.dead);
    SAME("panels", 0, M[0xF7A4], game.panels);
    for (i = 0; i < SHOTS; ++i) SAME("shot", i, !!M[0x6180 + i], !!shots[i].row);
    for (i = 0; M[0xFC59 + 5 * i] != 0xFF && in_live()[i].kind != 0xFF; ++i) {
        SAME("live", i, M[0xFC59 + 5 * i], in_live()[i].kind);
        SAME("live body", i, M[0xFC5A + 5 * i] >> 5, in_live()[i].body);
        SAME("live soul", i, (rd16(0xFC5C + 5 * i) - 0x6201) / 3, in_live()[i].soul);
    }
    SAME("end of live", i, M[0xFC59 + 5 * i], in_live()[i].kind);
    if (bad) {
        for (i = 0; i < BODIES; ++i)
            printf("body %d: x %02x y %02x cell %03x dir %02x flags %02x vy %d vx %d base %d life %02x, his x %02x y %02x flags %02x cell %03x\n", i, bodies[i].x, bodies[i].y, bodies[i].cell, bodies[i].dir, bodies[i].flags, bodies[i].vy, (int8_t)bodies[i].vx, bodies[i].base, souls[in_live()[i].soul & 127].life, M[0x6100 + 32 * i], M[0x6101 + 32 * i], M[0x6119 + 32 * i], rd16(0x6102 + 32 * i));
        in_list(t);
        printf("%s\n", t);
        printf("doors %04x %02x %02x, %04x %02x %02x; guns %02x%02x %02x%02x; crusher %02x %02x %02x magnets %02x %02x here %d idle %d roam %04x\n",
               M[0xF7B2] << 8 | M[0xF7B3], M[0xF7B4], M[0xF7B5], M[0xF7B6] << 8 | M[0xF7B7], M[0xF7B8], M[0xF7B9], M[0xF7BB], M[0xF7BC], M[0xF7C1], M[0xF7C2],
               M[0xF79E], M[0xF79F], M[0xF7A3], M[0xF7A1], M[0xF7A2], M[0xF79A], rd16(0xF972), rd16(0xF9AE));
    }
}

int main(int n, char **v)
{
    static const u16 menu[] = { 0xCCBF, 0 }, begin[] = { 0xCCC7, 0 }, enter[] = { 0xCCE8, 0 },
                     pass[] = { 0xCD57, 0xCCE8, 0xD447, 0xED5C, 0 }, after[] = { 0xCCE8, 0xD48D, 0 },
                     time[] = { 0xEDEB, 0xEDDA, 0 }, next[] = { 0xCCE8, 0xF5E3, 0xF751, 0 };
    FILE *f = fopen(v[1], "rb");
    long most = atol(v[2]), total = 0;
    int seed = atoi(v[3]), forced = n > 4 ? strtol(v[4], 0, 16) : -1, mode = seed & 1, dir = 0, i, e, k;
    static int there[256];
    int seen_rooms[256] = { 0 }, deaths = 0, fell = 0, times = 0, wins = 0, rooms = 0;
    u16 at;

    fread(M, 1, 65536, f);
    fclose(f);
    memcpy(memory, M, 65536);
    rs = seed * 7919 + 1;
    in_start();
    Z.pc = 0xCA40; Z.sp = 0x6000;
    while (total < most && !bad) {
        /* a new game: the menu clears this and leaves the mode */
        until(menu);
        memset(M + 0x6100, 0, 0xFF);
        M[0xF792] = mode;
        M[0xF7AA] = mode ? 0 : 0x2F;
        M[0xF78D] = 0;                  /* it keeps this from the last game too */
        M[0xF79C] = 0;                  /* the original can hang here: a game after one that ended while he died */
        wr16(0xF790, rnd() * 2 + 1);
        game.seed = rd16(0xF790);
        Z.pc = 0xCCC2;
        until(begin);
        rules(R_NEW_GAME, mode);
        until(enter);
        for (i = 0, at = rd16(0xF968); i < 255; ++i) {
            there[i] = i > 1 && i != 0x20 && i != 0x40 && rd16(at);
            at += 2 + rd16(at);
        }
        for (;;) {
            if (forced >= 0 || rnd() % 2 == 0) {        /* any room, for the tests to see all of them */
                do
                    k = forced >= 0 ? forced : (int)(rnd() % 255);
                while (forced < 0 && !there[k]);
                M[0xF786] = M[0x6200] = game.room = souls[0].room = k;
                M[0xF78B] = game.enter_x = 2 + rnd() % 24;
                M[0xF78C] = game.enter_y = 8 + 8 * (rnd() % 12);
                if (rnd() % 4 == 0) M[0xF7AF] = game.suit = mode ? 0xFF : 0;
                if (rnd() % 4 == 0) M[0xF7A4] = game.panels = 0;
                if (rnd() % 4 == 0) M[0xF7AB] = game.clock_on = 0xFF;
                if (rnd() % 3 == 0) { M[0xF7CD] = game.clock[3] = '0'; M[0xF7CE] = game.clock[4] = '0'; M[0xF7CC] = game.clock[2] = '0'; }
            }
            if (rnd() % 5 == 0) {       /* in the last room of the level, with the work done */
                M[0xF786] = M[0x6200] = game.room = souls[0].room = game.goal;
                M[0xF78B] = game.enter_x = 18 + rnd() % 6;
                M[0xF7A4] = game.panels = 0;
                M[0xF789] = game.got_card = 0xFF;
                if (!mode && rnd() % 5) M[0xF7AF] = game.suit = 0;
                M[0xF7AB] = game.clock_on = 0xFF;
            }
            if (M[0xF786] == 0xFF || M[0xF786] == 0 || M[0xF786] == 0x20 || M[0xF786] == 0x40)
                break;                      /* no room, or a page of the menu: the original breaks down in 0x20 */
            game.seed = rd16(0xF790);
            until(pass);
            rules(R_ENTER, 0);
            room_now = game.room;
            seen_rooms[room_now] = 1;
            ++rooms;
            look();
            while (!bad && total < most) {
                if (rnd() % 20 == 0) dir = rnd() % 3;
                if (rnd() % 4 == 0)
                    keys = (rnd() % 100 < 45 ? K_UP : 0) | (rnd() % 100 < 20 ? K_DOWN : 0) | (rnd() % 100 < (dir == 0 ? 85 : 4) ? K_LEFT : 0)
                         | (rnd() % 100 < (dir == 1 ? 85 : 4) ? K_RIGHT : 0) | (rnd() % 100 < 35 ? K_FIRE : 0);
                if (rnd() % 400 == 0) keys = 0;
                hist[passes & 31] = keys;
                at = until(pass);
                ++passes;
                ++total;
                if ((M[0xF7B2] != 0xFF && M[0xF7B2] >= 0x5E) || (M[0xF7B6] != 0xFF && M[0xF7B6] >= 0x5E)) {
                    ++fell;                 /* a door with no floor: the original writes over its own memory */
                    e = -1;
                    break;
                }
                e = 0;
                for (i = 0; i < 3 && !e; ++i)
                    e = rules(R_STEP, keys);
                k = at == 0xCD57 ? E_NONE : at == 0xCCE8 ? E_ROOM : at == 0xD447 ? E_DEAD : E_TIME;
                SAME("event", 0, k, e);
                if (e == E_NONE) look();
                if (e || bad) break;
                if (rnd() % 300 == 0) break;
            }
            if (bad || total >= most || e == -1) break;
            if (e == E_NONE) { Z.pc = 0xCCE8; continue; }
            if (e == E_ROOM) continue;
            if (e == E_DEAD) {
                ++deaths;
                for (i = 0; i < 50; ++i) rules(R_BEAT, 0);
                k = rules(R_LIFE_LOST, 0);
                at = until(after);
                SAME("another life", 0, at == 0xCCE8, k);
                if (at != 0xCCE8 || bad) break;
                continue;
            }
            ++times;
            at = until(time);
            k = rules(R_NEXT_LEVEL, 0);
            SAME("away in time", 0, at == 0xEDEB, k);
            if (!k || bad) break;
            ++wins;
            at = until(next);
            k = rules(R_LEVEL, 0);
            SAME("another level", 0, at == 0xCCE8, k);
            if (!k || bad) break;
        }
        mode ^= 1;
        Z.sp = 0;
        Z.pc = 0xCCA9;
    }
    for (i = k = 0; i < 256; ++i) k += seen_rooms[i];
    printf("seed %d: %ld passes, %d rooms entered, %d different, %d deaths, %d times out, %d levels won, %d doors fell: %s\n", seed, total, rooms, k, deaths, times, wins, fell, bad ? "DIFFERENT" : "equal");
    return bad != 0;
}
