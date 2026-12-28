#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>
#include <z80.h>

#include "irq/irq.h"
#include "mem/mem.h"
#include "game/machine.h"
#include "game/pages.h"
#include "rules/rules.h"

/* --- time ------------------------------------------------------------------*/

volatile uint8_t frames, steps_due;
static uint8_t vectors[63];         /* 32 of them, on a multiple of 32 */
static uint8_t part, frame_part;    /* sixths of a step */

static void frame(void)
{
    ++frames;
    part += frame_part;
    if (part >= 6) {
        part -= 6;
        ++steps_due;
    }
}

void machine_on(void)
{
    frame_part = 6;
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame);
    if (sp_video_is_60hz())
        frame_part = 5;
}

void frame_wait(void)
{
    uint8_t n = frames;

    while (n == frames)
        ;
}

void wait_steps(uint8_t n)
{
    uint8_t was = steps_due;

    while ((uint8_t)(steps_due - was) < n)
        ;
    steps_due = was;
}

uint8_t chance(void)
{
    return z80_inp(0x243B) ^ frames ^ (uint8_t)ZXN_READ_REG(0x1F);
}

/* --- keys ------------------------------------------------------------------*/

uint8_t control;

uint8_t key_row(uint8_t row)
{
    return (uint8_t)~z80_inp((uint16_t)row << 8 | 0xFE) & 0x1F;
}

uint8_t keys_read(void)
{
    uint8_t a, r = 0;

    switch (control) {
    case 0:                         /* Q up, A down, I left, O right, P fire */
        if (key_row(0xFB) & 1) r = K_UP;
        if (key_row(ROW_A) & 1) r |= K_DOWN;
        a = key_row(0xDF);
        if (a & 4) r |= K_LEFT;
        if (a & 2) r |= K_RIGHT;
        if (a & 1) r |= K_FIRE;
        break;
    case 1:                         /* 9 up, 8 down, 6 left, 7 right, 0 fire */
        a = key_row(ROW_0);
        if (a & 2) r = K_UP;
        if (a & 4) r |= K_DOWN;
        if (a & 16) r |= K_LEFT;
        if (a & 8) r |= K_RIGHT;
        if (a & 1) r |= K_FIRE;
        break;
    case 2:
        a = z80_inp(0x1F);
        if (a & 8) r = K_UP;
        if (a & 4) r |= K_DOWN;
        if (a & 2) r |= K_LEFT;
        if (a & 1) r |= K_RIGHT;
        if (a & 16) r |= K_FIRE;
        break;
    default:                        /* 7 up, 6 down, 5 left, 8 right, 0 fire */
        a = key_row(ROW_0);
        if (a & 8) r = K_UP;
        if (a & 16) r |= K_DOWN;
        if (a & 4) r |= K_RIGHT;
        if (a & 1) r |= K_FIRE;
        if (key_row(ROW_1) & 16) r |= K_LEFT;
    }
    return r;
}

/* --- the speaker -----------------------------------------------------------*/

/* A loop here takes the T-states of the original's, at 3.5 MHz. */
static void slow(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x00);
}

static void fast(void)
{
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);
    intrinsic_ei();
}

static void sweep(void) __naked __preserves_regs(b,c,h,l,iyl,iyh)
{
/* for (e = 256; e; --e) {
 *     speaker on; wait e * 16 T-states; speaker off;
 * } */
__asm
    ld e,0
sweep_1:
    ld a,0x10
    out (0xFE),a
    ld a,e
sweep_2:
    dec a
    jr nz,sweep_2
    out (0xFE),a
    dec e
    jr nz,sweep_1
    ret
__endasm;
}

void sound_sweep(void)
{
    slow();
    sweep();
    fast();
}

/* 100 times: the speaker on or off by chance, then the other way. HL is any number. */
static void noise(uint16_t seed) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
/* for (n = 100; n; --n) {
 *     level = chance bit; wait 1600 T-states; level = not level;
 * } */
    (void)seed;
__asm
    ld c,100
noise_1:
    ld d,h                          ; the next number: 5 times this one, and 1
    ld e,l
    add hl,hl
    add hl,hl
    add hl,de
    inc hl
    ld a,0x10
    and h
    out (0xFE),a
    ld b,123
noise_2:
    djnz noise_2
    cpl
    and 0x10
    out (0xFE),a
    dec c
    jr nz,noise_1
    ret
__endasm;
}

void sound_noise(void)
{
    static uint16_t seed = 1;

    seed += frames + 77;
    slow();
    noise(seed);
    fast();
}

void sound_click(uint8_t n)
{
    uint8_t k;

    z80_outp(0xFE, 0x10);
    for (; n; --n)
        for (k = 40; k; --k)        /* 34 microseconds */
            intrinsic_nop();
    z80_outp(0xFE, 0);
}

/* --- what the CPU sees -----------------------------------------------------*/

void files_off(void)
{
    ZXN_WRITE_MMU0(PAGE_ORIG);
    ZXN_WRITE_MMU1(PAGE_ORIG + 1);
    ZXN_WRITE_MMU2(PAGE_ORIG + 2);
    ZXN_WRITE_MMU3(PAGE_ORIG + 3);
}
