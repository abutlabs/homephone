/* The AG1171 line board, as pure logic with no hardware access.
 *
 * Hook decoder: turns the SHK (switch hook) level, sampled every few ms, into
 * "lifted", "hung up" and rotary-dial digits. A rotary dial breaks the loop
 * about 10 times a second per digit, so a short break is a dial pulse and
 * only a break longer than 500 ms means the handset went down.
 *
 * Ring cadence: RM and F/R levels for the AG1171's ringing, Dutch cadence
 * (1 s ringing, 4 s quiet), F/R toggled at 25 Hz. RM is high 1.05 s in every
 * 5 s (21%), below the datasheet's 33% limit, and drops 50 ms after F/R
 * settles high, as the datasheet asks (10-500 ms).
 *
 * The platform layer samples the pin and drives the pins; this file decides.
 * Times are milliseconds from any monotonic clock. */
#ifndef HP_LINE_H
#define HP_LINE_H

#include <stdint.h>

#define HP_DEBOUNCE_MS 10
#define HP_HANGUP_MS 500
#define HP_DIGIT_GAP_MS 300

typedef enum { HP_HOOK_NONE = 0, HP_HOOK_LIFTED, HP_HOOK_HUNG_UP, HP_HOOK_DIGIT } hp_hook_event;

typedef struct {
  int raw;           /* last sampled level: 1 = loop closed (handset lifted) */
  uint32_t raw_since;
  int stable;        /* debounced level */
  int off_hook;      /* what we've reported */
  uint32_t break_start;
  uint32_t last_make;
  int pulses;
} hp_hook_dec;

void hp_hook_init(hp_hook_dec *d, int level, uint32_t now);
/* Feed one sample. Returns an event; for HP_HOOK_DIGIT, *digit is 0-9. */
hp_hook_event hp_hook_feed(hp_hook_dec *d, int level, uint32_t now, int *digit);

#define HP_RING_HZ 25
#define HP_RING_ON_MS 1000
#define HP_RING_OFF_MS 4000
#define HP_RM_HOLD_MS 50

typedef struct {
  int ringing;
  uint32_t start;
  uint32_t stopped_at; /* when ringing stopped; RM drops HP_RM_HOLD_MS later */
  int rm, fr;          /* output levels */
} hp_ring;

void hp_ring_init(hp_ring *r);
void hp_ring_start(hp_ring *r, uint32_t now);
void hp_ring_stop(hp_ring *r, uint32_t now);
/* Updates r->rm and r->fr for time now. */
void hp_ring_step(hp_ring *r, uint32_t now);

#endif
