/* What the files of bank view share. */
#ifndef VIEW_INSIDE_H
#define VIEW_INSIDE_H

#include <stdint.h>

/* The palette of Layer 2, as tools/art/colours.py has it. */
#define FRONT     64                /* from here on in front of the sprites */
#define BEAM      64                /* 3: the middle of a shot, its ends, its light */
#define GLOW      67                /* 3 that change */
#define BAR_FULL  70                /* 6 */
#define BAR_EMPTY 76                /* 2 */
#define STAR      78                /* 3 */

extern uint8_t page_front, page_back;

void tile_at(uint16_t t, uint8_t row, uint8_t col, uint8_t l2);
void tile_draw(uint16_t cell, uint8_t l2);      /* then map_back */
void map_back(void);
void bar(uint8_t l2);

void bodies_new(void);              /* nobody has an old place */
void bodies_hide(void);
void bodies_draw(uint8_t part);

void front_scroll(uint16_t cell);
void front_stars(uint8_t new_ones);
void front_dust(uint8_t start);
void front_light(uint8_t column);

#endif
