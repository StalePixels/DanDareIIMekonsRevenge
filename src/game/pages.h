/* The RAM of the game, in 8K pages. src/spooge.h has those of the start-up.
 *
 *   18 to 23   Layer 2
 *   84 to 89   the second Layer 2: a room is drawn on the hidden one
 *   32 to 39   code banks rules, view, flow, setup (banks.mk)
 *   43         our own pictures (data/)
 *   44         the dust of a picture that goes to pieces
 *   48 to 52   the original from 0x6400 on
 *   53 to 58   the tiles, 128 in a page: sets A, B and C
 *   59 to 65   the figures
 *   66 to 73   the figures, cut for sprites
 *
 * In play the CPU sees 48 to 51 at 0x0000 to 0x7FFF, main memory at 0x8000 and a code
 * bank at 0xC000. For the card, the first four are as a NEX finds them: files_on and
 * files_off in machine.h. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES   16
#define BANK_VIEW    17
#define BANK_FLOW    18
#define BANK_SETUP   19

#define PAGE_L2      18
#define PAGE_L2_B    84             /* to 89: 16K bank 42 */
#define PAGE_OWN     43
#define PAGE_DUST    44
#define PAGE_ORIG    48
#define PAGE_TILES   53
#define PAGE_FIGURES 59
#define PAGE_CUT     66

#endif
