/* The handset: earpiece and microphone, 8 kHz mono, 20 ms frames.
 *
 * One thread runs all the time. Each 20 ms it reads a frame from the
 * microphone and writes a frame to the earpiece: a tone if one is set, else
 * the far end's voice during a call, else silence. Keeping the stream open is
 * also how the ESP32's I2S codec works.
 *
 * Mock audio (no sound card) sends test pips as the microphone and measures
 * what arrives at the earpiece. */
#ifndef HP_AUDIO_H
#define HP_AUDIO_H

#include <stddef.h>
#include <stdint.h>

#include "hp_tones.h"

typedef void (*mic_sink)(const uint8_t *alaw, size_t n);

int audio_start(const char *device_hint, int mock);
void audio_stop(void);
void audio_tone(hp_tone t);
/* During a call: mic frames go to sink (A-law), and audio_play() is heard. */
void audio_call(int on, mic_sink sink);
void audio_play(const uint8_t *alaw, size_t n); /* from the network */
float audio_level(void);      /* loudness of what the earpiece plays, smoothed */
float audio_peak_level(void); /* loudest call frame so far (for tests) */

/* For the platform's audio loop (posix/audio_common.c): one 20 ms frame of
 * microphone in (8 kHz, 160 samples), one frame for the earpiece out. */
void audio_step(const int16_t *mic, int16_t *ear);

#endif
