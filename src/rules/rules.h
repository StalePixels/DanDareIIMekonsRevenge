/* The rules. They change this state and never draw: they say which cell shows
 * which tile, and the view draws it. docs/map.md has the rules in words.
 *
 * An address such as 0xF7F4 is one of the original's memory. ORIG reads the rooms,
 * tiles and figures of the player's file there, and TAB its small tables. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#ifdef HOST
#pragma pack(push, 1)              /* the layout of the Next, for the tests */
#endif

#define ROWS       19               /* of the play area, 32 cells each */
#define CELLS      (ROWS * 32)
#define NONE       0xFF

/* In play the CPU sees the original from 0x6400 on at 0x0000 to 0x7FFF. Its code is not
 * used, so what only the rules use is in its place, from 0xCA40 on. */
#ifdef HOST
extern uint8_t memory[65536];
#define ORIG_PTR(a) (&memory[(uint16_t)(a)])
#define TAB_PTR(a)  ORIG_PTR(a)
#else
#define ORIG_PTR(a) ((uint8_t *)((uint16_t)(a) - 0x6400))   /* pages 48 to 51 at 0x0000 */
#define TAB_PTR(a)  (&tables[(uint16_t)(a) - TAB_FIRST])
#endif
#define ORIG(a)    (*ORIG_PTR(a))
#define TAB(a)     (*TAB_PTR(a))
#define TAB_FIRST  0xF730
#define TAB_SIZE   0x528            /* to 0xFC57 */
extern uint8_t tables[TAB_SIZE];

/* The door: 6 tiles as it goes up, and 6 as it comes down. */
#define DOOR_FIRST 0xF4A5
#define DOOR_SIZE  12
#ifdef HOST
#define door_tiles (memory + DOOR_FIRST)
#else
extern uint8_t door_tiles[DOOR_SIZE];
#endif

#define A_GLYPHS   0x9800           /* the bits of tile n of set A: + 8n */
#define B_GLYPHS   0xA100
#define C_GLYPHS   0xAA00
#define FIGURES    0xB300           /* figure n: + 96n, 24 rows of 4 bytes */

/* --- keys ------------------------------------------------------------------*/
#define K_UP    1
#define K_DOWN  2
#define K_LEFT  4
#define K_RIGHT 8
#define K_FIRE  16

/* --- somebody in the room --------------------------------------------------*/
#define BODIES 3                    /* 0 is the player */

typedef struct {
    uint8_t x;                      /* cell, or NONE */
    uint8_t y;                      /* line */
    uint16_t cell;                  /* of his top left: y / 8 * 32 + x */
    uint8_t figure;
    uint8_t drawn;                  /* what the shadow has of him: */
    uint8_t old_x, old_y, old_figure;
    uint16_t old_cell;
    int8_t vy;                      /* up is positive, lines a pass */
    uint8_t vx;                     /* -31 to 31. Bits 3 and 4 are the speed */
    uint8_t dir;                    /* 0 to 3 left, 4 to 6 between, 7 to 10 right,
                                       15 to the front. Bit 7: a script runs */
    uint16_t path;                  /* how he bobs: an address in the tables, or 0 */
    uint8_t base;                   /* the first figure of his kind */
    uint16_t script;                /* the figures of a script */
    uint8_t reload;
    uint8_t whim;                   /* where he wanders to */
    uint8_t flags;
} body_t;
#define F_PUSH   0x01               /* something under him: up */
#define F_DYING  0x02
#define F_SEEN   0x10               /* he woke the crusher */
#define F_BORED  0x80               /* he looks for nobody */

/* The world has 160 of them. `life` has the kind in bits 0 to 2 and the energy above. */
typedef struct { uint8_t room, life; } soul_t;
#define SOULS 160
#define KIND(s) ((s)->life & 7)     /* 0 Dan, 1 the Mekon, 2 Treen, 3 Dan's man */

typedef struct { uint8_t kind, body, soul; } live_t;   /* those in the room, to NONE */

typedef struct {
    uint8_t row;                    /* 0: free */
    uint8_t left;                   /* flies to the left */
    uint16_t cell;                  /* where it left the gun */
    uint8_t life;                   /* from 39, 2 less a pass */
    uint8_t line, count;            /* the line in the cell, and the cells it can reach */
} shot_t;
#define SHOTS 30

typedef struct {                    /* a text over the play area */
    uint16_t cell;                  /* its corner. first byte NONE: free, in `there` */
    uint8_t there, w, h, time;
} window_t;

/* --- the state -------------------------------------------------------------*/

typedef struct {
    uint8_t mode;                   /* who plays: 0 Dan, 1 the Mekon */
    uint8_t room, level, lives;
    uint8_t enter_x, enter_y;       /* where the player comes in */
    uint8_t score[8], clock[5];     /* digits '0' to '9', the lowest first */
    uint8_t extra_at;               /* the digit that gives a life next */
    uint8_t clock_on, tick;
    uint8_t panels;                 /* that are left to shoot */
    uint8_t goal, next_room;
    uint8_t dead;                   /* NONE: he dies. 100: he is dead */
    uint8_t got_card, no_magnets, suit, gun;
    uint8_t field_off;
    uint16_t message;               /* to show in the next room */
    uint16_t seed;
    uint8_t beam;                   /* a shot was on its way: it sounds */
} game_t;

extern game_t game;
extern body_t bodies[BODIES + 1];
extern shot_t shots[SHOTS];
extern soul_t souls[SOULS + 1];
extern window_t windows[2];

/* --- what the rules show ---------------------------------------------------
 *
 * shown[cell] is a tile: 0 to 255 set A, 256 set B, 512 set C. Rows 19 to 23 are the
 * panel. A cell that changes also goes in `changed`, unless `all_new` is set. */
#define SET_A 0
#define SET_B 0x100
#define SET_C 0x200
extern uint16_t shown[768];
#define CHANGES 256
extern uint16_t changed[CHANGES];
extern uint8_t n_changed;           /* wraps to all_new */
extern uint8_t all_new;
extern uint8_t rolls;               /* the tiles that move did so, this many times */

/* The beams in the air, for the view: cell, line and the bits of each piece. */
typedef struct { uint16_t cell; uint8_t line, bits; } beam_t;
#define BEAMS 96
extern beam_t beams[BEAMS];
extern uint8_t n_beams;

/* --- to run them -----------------------------------------------------------*/

/* What a pass needs: bank rules. */
#define R_STEP       1              /* 1/50 s, with the keys in n. Gives an E_ */
#define R_BEAT       2              /* 1/50 s of the crusher only */
#define R_MESSAGE    3              /* the text at address n */
#define R_LOW        4              /* the same, at the bottom */
#define R_CLEAR      5              /* ends the texts */
#define R_SHIP_BEAT  6              /* 1/50 s of the lights of the menu */
#define R_WELCOME    7              /* the text that waits for the next room */
#define R_TOP_TEXT   8              /* the text of a new top score */
/* What comes between: bank setup. */
#define R_SETUP      32
#define R_NEW_GAME   32             /* n: the mode */
#define R_ENTER      33             /* into game.room. R_WELCOME comes after it */
#define R_LIFE_LOST  34             /* gives 1 when there is another life */
#define R_LEVEL      35             /* gives 0 after the last level */
#define R_NEXT_LEVEL 36             /* gives 1: the player got away in time */
#define R_RECORD     37             /* gives 1 for a new top score, on an empty screen */
#define R_PANEL      38             /* the empty panel in shown[] */
#define R_SHIP       39             /* the picture of the menu. n 1: it is in pieces */
#define R_PAGES      40             /* room n of the menus, three pages of 8 rows, in PAGES */

#define E_NONE  0
#define E_ROOM  1                   /* the player went to another room */
#define E_DEAD  2
#define E_TIME  3                   /* the clock is at zero */

uint16_t rules(uint8_t what, uint16_t n);       /* from main memory */
extern uint8_t step;                /* 0 to 2, the next one of the pass */

/* The pages of the menu: 768 tiles of set C, where the view can read them. */
#define PAGES ((const uint8_t *)0x7940)

/* What the rules ask of the rest: they wait for it. */
void show_flash(void);              /* the lights go on and off */
uint8_t chance(void);               /* R of the Z80 */

#ifdef HOST
#pragma pack(pop)
#endif
#endif
