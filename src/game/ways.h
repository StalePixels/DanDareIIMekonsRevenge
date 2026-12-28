/* Calls from one bank to another go through main memory. */
#ifndef WAYS_H
#define WAYS_H

#include <stdint.h>

typedef struct {
    uint8_t what;
    uint16_t n;
} request_t;

/* The banks. Call them with rules() and view(), which are in main memory. */
void *rules_run(void *request);
void *setup_run(void *request);
#ifdef HOST
uint16_t rules_play(uint8_t what, uint16_t n);
uint16_t rules_setup(uint8_t what, uint16_t n);
#endif
void *view_run(void *request);

#endif
