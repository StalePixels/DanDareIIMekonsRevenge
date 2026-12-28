/* The ways to the banks. */
#include <stdint.h>

#include "mem/mem.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/ways.h"
#include "rules/rules.h"
#include "view/view.h"

uint16_t dust_left;

uint16_t rules(uint8_t what, uint16_t n)
{
    request_t q;

    q.what = what;
    q.n = n;
    if (what >= R_SETUP)
        return (uint16_t)sp_far16_ptr(setup_run, &q, SP_BANK16(BANK_SETUP));
    return (uint16_t)sp_far16_ptr(rules_run, &q, SP_BANK16(BANK_RULES));
}

void view(uint8_t what, uint16_t n)
{
    request_t q;

    q.what = what;
    q.n = n;
    sp_far16_ptr(view_run, &q, SP_BANK16(BANK_VIEW));
}

void show_flash(void)
{
    uint8_t n;

    for (n = 1; n != 5; ++n) {
        wait_steps(1);
        view(V_TONE, n & 1 ? TONE_FLASH : TONE_NORMAL);
    }
}
