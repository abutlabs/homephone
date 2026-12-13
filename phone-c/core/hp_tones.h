/* Telephone tones for the earpiece, generated on the fly (no sound files).
 * European (CEPT) style, the same as the Python phone: 425 Hz dial tone,
 * ringback 1 s on / 4 s off, busy 0.5 s on / 0.5 s off. */
#ifndef HP_TONES_H
#define HP_TONES_H

#include <stddef.h>
#include <stdint.h>

typedef enum { HP_TONE_NONE = 0, HP_TONE_DIAL, HP_TONE_RINGBACK, HP_TONE_BUSY, HP_TONE_PIPS } hp_tone;

typedef struct {
  hp_tone tone;
  uint32_t pos; /* samples since the tone started */
} hp_tone_gen;

const char *hp_tone_name(hp_tone t);
void hp_tone_set(hp_tone_gen *g, hp_tone t);
/* Fills n samples at 8 kHz. HP_TONE_NONE gives silence. */
void hp_tone_fill(hp_tone_gen *g, int16_t *out, size_t n);

#endif
