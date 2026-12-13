#include "hp_tones.h"

#include <math.h>

#include "hp_g711.h"

#define PI_F 3.14159265f

const char *hp_tone_name(hp_tone t) {
  switch (t) {
    case HP_TONE_DIAL: return "dial";
    case HP_TONE_RINGBACK: return "ringback";
    case HP_TONE_BUSY: return "busy";
    case HP_TONE_PIPS: return "pips";
    default: return "none";
  }
}

void hp_tone_set(hp_tone_gen *g, hp_tone t) {
  if (g->tone != t) g->pos = 0;
  g->tone = t;
}

/* freq, volume, on and off time (ms; off 0 = continuous) */
static void params(hp_tone t, float *freq, float *vol, uint32_t *on_ms, uint32_t *off_ms) {
  *freq = 425.0f;
  *vol = 0.3f;
  *on_ms = 1000;
  *off_ms = 0;
  switch (t) {
    case HP_TONE_RINGBACK: *off_ms = 4000; break;
    case HP_TONE_BUSY: *on_ms = 500; *off_ms = 500; break;
    case HP_TONE_PIPS: *freq = 660.0f; *vol = 0.2f; *on_ms = 300; *off_ms = 1700; break;
    default: break;
  }
}

void hp_tone_fill(hp_tone_gen *g, int16_t *out, size_t n) {
  if (g->tone == HP_TONE_NONE) {
    for (size_t i = 0; i < n; i++) out[i] = 0;
    return;
  }
  float freq, vol;
  uint32_t on_ms, off_ms;
  params(g->tone, &freq, &vol, &on_ms, &off_ms);
  uint32_t period = (on_ms + off_ms) * (HP_RATE / 1000);
  uint32_t on = on_ms * (HP_RATE / 1000);
  for (size_t i = 0; i < n; i++, g->pos++) {
    uint32_t p = off_ms ? g->pos % period : g->pos;
    if (p >= on && off_ms) {
      out[i] = 0;
      continue;
    }
    /* Short fade in and out at the edges of each burst, so it doesn't click. */
    float env = 1.0f;
    uint32_t edge = HP_RATE / 100; /* 10 ms */
    if (off_ms) {
      if (p < edge) env = (float)p / edge;
      else if (on - p < edge) env = (float)(on - p) / edge;
    }
    out[i] = (int16_t)(sinf(2.0f * PI_F * freq * (float)(g->pos % HP_RATE) / HP_RATE) * vol * env * 32767.0f);
  }
}
