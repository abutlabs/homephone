#include "hp_line.h"

#include <string.h>

void hp_hook_init(hp_hook_dec *d, int level, uint32_t now) {
  d->raw = level;
  d->raw_since = now;
  d->stable = level;
  d->off_hook = level;
  d->break_start = now;
  d->last_make = now;
  d->pulses = 0;
}

hp_hook_event hp_hook_feed(hp_hook_dec *d, int level, uint32_t now, int *digit) {
  if (level != d->raw) {
    d->raw = level;
    d->raw_since = now;
  }
  /* Debounce: a level counts once it has held for HP_DEBOUNCE_MS. */
  if (d->raw != d->stable && now - d->raw_since >= HP_DEBOUNCE_MS) {
    d->stable = d->raw;
    if (d->stable) { /* loop closed */
      if (!d->off_hook) {
        d->off_hook = 1;
        d->pulses = 0;
        d->last_make = now;
        return HP_HOOK_LIFTED;
      }
      d->pulses++; /* end of a short break while lifted: one dial pulse */
      d->last_make = now;
    } else {
      d->break_start = d->raw_since;
    }
  }
  if (d->off_hook && !d->stable && now - d->break_start >= HP_HANGUP_MS) {
    d->off_hook = 0;
    d->pulses = 0;
    return HP_HOOK_HUNG_UP;
  }
  if (d->off_hook && d->stable && d->pulses && now - d->last_make >= HP_DIGIT_GAP_MS) {
    if (digit) *digit = d->pulses % 10;
    d->pulses = 0;
    return HP_HOOK_DIGIT;
  }
  return HP_HOOK_NONE;
}

void hp_ring_init(hp_ring *r) {
  memset(r, 0, sizeof *r);
  r->ringing = 0;
  r->start = 0;
  r->stopped_at = 0;
  r->rm = 0;
  r->fr = 1;
}

void hp_ring_start(hp_ring *r, uint32_t now) {
  if (r->ringing) return;
  r->ringing = 1;
  r->start = now;
  r->tripped = 0;
}

void hp_ring_stop(hp_ring *r, uint32_t now) {
  if (!r->ringing) return;
  r->ringing = 0;
  r->stopped_at = now;
}

static void step_cadence(hp_ring *r, uint32_t now);

/* Accounts the time RM was high since the last call and trips if needed. */
static void guard(hp_ring *r, uint32_t now) {
  if (!r->started) {
    r->started = 1;
    r->last = r->bucket_t0 = now;
  }
  uint32_t dt = now - r->last;
  r->last = now;
  for (int n = 0; now - r->bucket_t0 >= HP_GUARD_BUCKET_MS; n++) {
    if (n >= HP_GUARD_BUCKETS) { /* a long gap: everything is old */
      memset(r->bucket, 0, sizeof r->bucket);
      r->sum = 0;
      r->bucket_t0 = now;
      break;
    }
    r->bi = (r->bi + 1) % HP_GUARD_BUCKETS;
    r->sum -= r->bucket[r->bi];
    r->bucket[r->bi] = 0;
    r->bucket_t0 += HP_GUARD_BUCKET_MS;
  }
  if (r->rm) { /* RM was high since the last call */
    r->bucket[r->bi] = (uint16_t)(r->bucket[r->bi] + dt);
    r->sum += dt;
  }
}

static void guard_check(hp_ring *r, uint32_t now) {
  if (r->rm) {
    if (!r->high) {
      r->high = 1;
      r->high_since = now;
    }
    if (now - r->high_since > HP_GUARD_MAX_ON_MS || r->sum > HP_GUARD_MAX_DUTY_MS) r->tripped = 1;
  } else {
    r->high = 0;
  }
  if (r->tripped) {
    r->rm = 0;
    r->fr = 1;
    r->high = 0;
  }
}

void hp_ring_step(hp_ring *r, uint32_t now) {
  guard(r, now);
  step_cadence(r, now);
  guard_check(r, now);
}

static void step_cadence(hp_ring *r, uint32_t now) {
  if (!r->ringing) {
    r->fr = 1;
    /* Keep RM up briefly after F/R settles high, then drop it. */
    if (r->rm && now - r->stopped_at >= HP_RM_HOLD_MS) r->rm = 0;
    return;
  }
  uint32_t p = (now - r->start) % (HP_RING_ON_MS + HP_RING_OFF_MS);
  if (p < HP_RING_ON_MS) {
    uint32_t half = 1000 / (2 * HP_RING_HZ); /* 20 ms */
    r->rm = 1;
    r->fr = (int)((p / half) % 2 == 0 ? 0 : 1);
  } else {
    r->fr = 1;
    r->rm = (p < HP_RING_ON_MS + HP_RM_HOLD_MS);
  }
}
