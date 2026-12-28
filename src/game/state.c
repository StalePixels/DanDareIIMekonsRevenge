/* The state of the game that more than one bank reads. In main memory. */
#include <stdint.h>
#include "rules/rules.h"
#define STATE_ONLY
#include "rules/shared.h"

game_t game;
body_t bodies[BODIES + 1];
shot_t shots[SHOTS];
soul_t souls[SOULS + 1];
window_t windows[2];
uint16_t shown[768];
uint16_t changed[CHANGES];
uint8_t n_changed, all_new, rolls;
beam_t beams[BEAMS];
uint8_t n_beams, step;
#ifndef HOST
uint8_t tables[TAB_SIZE];
uint8_t door_tiles[DOOR_SIZE];
#endif

/* What the two banks of the rules share. */
#ifdef HOST
uint8_t tile[772], flag[772], lit[CELLS * 8];
#endif
live_t live[N_LIVE];
uint8_t n_here;
uint16_t rooms_at;
uint8_t last_right;
uint16_t idle;
uint8_t jump_wait;
uint8_t roam;
mover_t movers[MAX_MOVERS];
uint8_t n_movers, beat;
uint8_t in_menu;
door_t doors[2];
turret_t turrets[2];
crusher_t crusher;
uint8_t magnet, magnet2, magnet_kind;
uint8_t drops[5];
uint8_t n_drops;
uint8_t drop_at[2];
blast_t blasts[4];
uint8_t n_blasts;
