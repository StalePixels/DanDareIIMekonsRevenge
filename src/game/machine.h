/* Time, keys, the speaker, and what the CPU sees. In main memory. */
#ifndef MACHINE_H
#define MACHINE_H

#include <stdint.h>

/* --- time ------------------------------------------------------------------
 *
 * The interrupt counts frames, and steps of 1/50 s. At 60 Hz a step is 1.2 frames. */
extern volatile uint8_t frames, steps_due;

void machine_on(void);              /* the interrupts, once */
void frame_wait(void);              /* to the next frame */
void wait_steps(uint8_t n);         /* n * 1/50 s, from now */

/* --- keys ------------------------------------------------------------------*/
extern uint8_t control;             /* 0 keyboard, 1 Sinclair, 2 Kempston, 3 cursor */
uint8_t keys_read(void);            /* K_ of rules.h */
uint8_t key_row(uint8_t row);       /* the keys that are down in a half row: bits 0 to 4 */
#define ROW_CAPS  0xFE              /* CAPS SHIFT Z X C V */
#define ROW_A     0xFD
#define ROW_1     0xF7
#define ROW_0     0xEF
#define ROW_ENTER 0xBF

/* --- the speaker -----------------------------------------------------------
 *
 * These have the times of the original's own loops. The game stands still. */
void sound_sweep(void);             /* it falls away: the start, and the end of a game */
void sound_noise(void);             /* the end of the time */
void sound_click(uint8_t n);        /* on for n cells of a shot */

/* --- what the CPU sees -----------------------------------------------------*/
void files_off(void);               /* the original at 0x0000 to 0x7FFF */

/* --- the banks -------------------------------------------------------------*/
void view(uint8_t what, uint16_t n);

#endif
