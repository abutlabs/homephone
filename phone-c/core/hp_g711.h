/* G.711 A-law, the codec of the old telephone network.
 *
 * Call audio is 8 kHz mono, 20 ms per packet (160 samples, 160 bytes).
 * It needs no library, costs almost no CPU, and suits the AG1171 line board,
 * which passes telephone-band audio (300-3400 Hz) anyway. */
#ifndef HP_G711_H
#define HP_G711_H

#include <stddef.h>
#include <stdint.h>

#define HP_RATE 8000
#define HP_FRAME 160 /* 20 ms at 8 kHz */

uint8_t hp_alaw_encode(int16_t pcm);
int16_t hp_alaw_decode(uint8_t alaw);
void hp_alaw_encode_buf(const int16_t *pcm, uint8_t *out, size_t n);
void hp_alaw_decode_buf(const uint8_t *in, int16_t *pcm, size_t n);

/* Loudness of a buffer, 0..1 (RMS). */
float hp_rms(const int16_t *pcm, size_t n);

#endif
