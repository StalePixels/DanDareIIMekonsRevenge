/* The order of things: the loads, the menu, a game, its ends. Times are the original's. */
#pragma max_allocs_per_node 3000     /* see rules.c */
#include <stdint.h>
#include <string.h>
#include <arch/zxn.h>
#include <z80.h>

#include "mem/mem.h"
#include "spooge.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"
#include "view/view.h"
#include "flow/flow.h"

/* Measured on the original: a step of the dust, and the white picture. */
#define DUST_STEPS  (1 + (uint8_t)(dust_left / 110))    /* the less dust, the faster */
#define WHITE_STEPS 12

/* --- the loads -------------------------------------------------------------*/

/* A figure of 32 by 24 becomes four sprite patterns of 16 by 16, the last 8 rows of the
 * lower two empty. Eight figures to a page. */
static void figures_cut(void)
{
    pic_t pic;
    uint8_t n, k, y;
    uint16_t at;
    uint8_t *to;
    const uint8_t *from;

    for (n = 0; n != 62; ++n) {
        pic_get(PIC_FIGURES_00_TREEN_LEFT0 + n, &pic);
        ZXN_WRITE_MMU2(pic.page);
        ZXN_WRITE_MMU3(PAGE_CUT + (n >> 3));
        to = (uint8_t *)0x6000 + ((uint16_t)(n & 7) << 10);
        for (k = 0; k != 4; ++k) {
            at = pic.off;
            if (k & 1)
                at += 16;
            if (k & 2)
                at += 512;
            from = (const uint8_t *)(at | 0x4000);
            for (y = 0; y != 16; ++y, to += 16) {
                if (k & 2 && y >= 8) {
                    memset(to, PIC_TRANSPARENT, 16);
                    continue;
                }
                memcpy(to, from, 16);
                from += 32;
            }
        }
    }
    ZXN_WRITE_MMU2(10);
    ZXN_WRITE_MMU3(11);
}

static void loads(void)
{
    uint8_t failed;

    failed = load_group(GROUP_GAME);
    if (failed) {                   /* the card went away: nothing can be shown */
        for (;;)
            z80_outp(0xFE, 2);
    }
    load_palette(SET_FIGURES, RPC_SELECT_SPRITES_PALETTE_0);
    load_palette(SET_TILES, RPC_SELECT_LAYER_2_PALETTE_0);
    figures_cut();
    ZXN_WRITE_MMU2(DAT_PAGE(DATA_GAME, DAT_TABLES));
    memcpy(tables, (const uint8_t *)0x4000 + DAT_OFS(DAT_TABLES), TAB_SIZE);
    ZXN_WRITE_MMU2(DAT_PAGE(DATA_GAME, DAT_DOOR));
    memcpy(door_tiles, (const uint8_t *)0x4000 + DAT_OFS(DAT_DOOR), DOOR_SIZE);
    ZXN_WRITE_MMU2(10);
}

/* --- the menu --------------------------------------------------------------*/

static uint16_t page_at;            /* the column that comes in next, in PAGES */

/* One step of the menu's picture. */
static void menu_step(void)
{
    wait_steps(1);
    view(V_STARS, 0);
    rules(R_SHIP_BEAT, 0);
    view(V_FRAME, 3);
}

/* The next page comes in from the right. */
static void page_in(void)
{
    uint8_t n;

    for (n = 32; n; --n) {
        wait_steps(1);
        view(V_SCROLL, page_at);
        if ((++page_at & 31) == 0) {
            page_at += 224;
            if (page_at == 768)
                page_at = 0;
        }
        view(V_STARS, 0);
        rules(R_SHIP_BEAT, 0);
        view(V_FRAME, 3);
    }
}

/* A key from 1 to `most`, or fire for 1. */
static uint8_t choice(uint8_t most)
{
    uint8_t k, n;

    for (;;) {
        menu_step();
        k = key_row(ROW_1);
        for (n = 1; n <= most; ++n, k >>= 1)
            if (k & 1)
                return n;
        if (most == 2 && keys_read() & K_FIRE)
            return 1;
    }
}

static void picture(uint8_t in_pieces)
{
    view(V_CLEAR, 0);
    rules(R_SHIP, in_pieces);
    view(V_ROOM, 0);
}

/* Gives who plays: 0 Dan, 1 the Mekon. */
static uint8_t menu(void)
{
    uint8_t n, k;

    picture(0);
    view(V_STARS, 1);
    rules(R_PAGES, 0x00);
    page_at = 0;
    for (;;) {
        page_in();
        for (n = 200; n; --n) {
            menu_step();
            k = key_row(ROW_A);
            if (k == 2 || keys_read() & K_FIRE) {       /* S */
                rules(R_PAGES, 0x20);
                page_at = 256;
                page_in();
                k = choice(2);
                page_in();          /* who made it */
                for (n = 100; n; --n)
                    menu_step();
                return k - 1;
            }
            if (k == 4) {           /* D */
                rules(R_PAGES, 0x20);
                page_at = 0;
                page_in();
                control = choice(4) - 1;
                rules(R_PAGES, 0x00);
                break;
            }
        }
    }
}

/* --- the ends --------------------------------------------------------------*/

static void show_text(uint16_t a)
{
    rules(R_MESSAGE, a);
    view(V_FRAME, 3);
}

static void dust(uint8_t n, uint8_t stop)
{
    view(V_DUST, 1);
    for (; n; --n) {
        wait_steps(DUST_STEPS);
        view(V_DUST, 0);
        if (stop && keys_read() & K_FIRE)
            return;
    }
}

static void record(void)
{
    if (!rules(R_RECORD, 0))
        return;
    rules(R_TOP_TEXT, 0);
    view(V_CLEAR, 0);
    view(V_ROOM, 0);
    wait_steps(100);
    dust(100, 1);
}

static void won(uint8_t mode)
{
    uint8_t n;

    rules(R_CLEAR, 0);
    view(V_FRAME, 3);
    if (mode) {
        picture(0);
        view(V_STARS, 1);
        rules(R_LOW, 0xFBA8);
        for (n = 255; n; --n) {
            menu_step();
            menu_step();
        }
        return;
    }
    show_text(0xFB3A);
    wait_steps(250);
    wait_steps(100);
    picture(1);
    for (n = 16; n != 32; ++n) {
        view(V_LIGHT, n);
        wait_steps(5);
        view(V_LIGHT, n | 0x80);
    }
    wait_steps(200);
    dust(100, 0);
    show_text(0xFB20);
    wait_steps(250);
}

/* The time is up. Gives 1 for another level. */
static uint8_t time_up(void)
{
    uint8_t n;

    rules(R_CLEAR, 0);
    view(V_FRAME, 3);
    view(V_TONE, TONE_WHITE);
    wait_steps(WHITE_STEPS);
    for (n = 20; n; --n) {
        sound_noise();
        wait_steps(1);
        view(V_TONE, TONE_COLD);
        sound_noise();
        wait_steps(1);
        view(V_TONE, TONE_FLASH);
    }
    wait_steps(1);
    view(V_TONE, TONE_NORMAL);
    if (rules(R_NEXT_LEVEL, 0)) {
        if (rules(R_LEVEL, 0))
            return 1;
        won(game.mode);
        return 0;
    }
    show_text(0xFB9A);
    wait_steps(100);
    record();
    return 0;
}

/* --- a game ----------------------------------------------------------------*/

static void panel(void)
{
    rules(R_PANEL, 0);
    view(V_PANEL, 0);
}

static void pause(void)
{
    while (key_row(ROW_CAPS) & 1)
        frame_wait();
    while (!(key_row(ROW_CAPS) & 1))
        frame_wait();
    while (key_row(ROW_CAPS) & 1)
        frame_wait();
    steps_due = 0;
}

/* The passes in a room. Gives an E_, or 0 when the player gives up. */
static uint8_t play(void)
{
    uint8_t e, part;

    steps_due = 0;
    for (;;) {
        if (!step) {
            if (key_row(ROW_ENTER) == 3)
                return E_NONE;
            if (key_row(ROW_CAPS) & 1)
                pause();
        }
        part = step + 1;
        e = (uint8_t)rules(R_STEP, keys_read());
        if (part == 1)
            for (; game.beam; --game.beam)
                sound_click(12);
        while (!steps_due)
            ;
        if (steps_due > 4)
            steps_due = 1;
        --steps_due;
        if (e)
            return e;
        view(V_FRAME, part);
    }
}

static void new_game(uint8_t mode)
{
    uint8_t e, n;

    view(V_CLEAR, 0);
    sound_sweep();
    rules(R_NEW_GAME, mode);
    panel();
    for (;;) {
        rules(R_ENTER, 0);
        rules(R_WELCOME, 0);
        view(V_ROOM, 0);
        e = play();
        if (e == E_NONE)
            return;
        if (e == E_DEAD) {
            for (n = 50; n; --n) {
                wait_steps(1);
                rules(R_BEAT, 0);
                view(V_FRAME, 3);
            }
            if (rules(R_LIFE_LOST, 0)) {
                panel();
                continue;
            }
            show_text(game.mode ? 0xFB5A : 0xFB6E);
            view(V_PANEL, 0);
            sound_sweep();
            wait_steps(150);
            return;
        }
        if (e == E_TIME && !time_up())
            return;
    }
}

void *flow_run(void)
{
    loads();
    machine_on();
    files_off();
    view(V_START, 0);
    control = 1;
    for (;;)
        new_game(menu());
}
