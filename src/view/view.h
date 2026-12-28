/* The picture. It reads the state and never changes it. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>

#define V_START    1                /* once */
#define V_ROOM     2                /* all of shown[], on the hidden Layer 2, then to the front */
#define V_FRAME    3                /* a frame. n: 1 to 3, how far the pass is */
#define V_PANEL    4                /* score, clock, lives and energy in shown[] */
#define V_TONE     5                /* the light, a TONE_ */
#define V_CLEAR    6                /* black */
#define V_SCROLL   7                /* the lower third 8 pixels to the left. n: the cell of the
                                       pages that comes in at the top right */
#define V_STARS    8                /* n: 1 new stars, 0 a step of them */
#define V_DUST     9                /* the picture goes to pieces. n: 1 to start, 0 a step */
#define V_LIGHT    10               /* a small light at column n of the ship's line. Bit 7: off */

extern uint16_t dust_left;          /* in the air */

#define TONE_NORMAL 0
#define TONE_FLASH  1
#define TONE_WHITE  2
#define TONE_COLD   3

#endif
