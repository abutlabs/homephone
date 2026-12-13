/* The part of the handset that is the same on every platform: what the
 * earpiece plays (tone, the far end, or silence), the jitter buffer, and
 * sending the microphone during a call. Each platform's audio loop calls
 * audio_step() every 20 ms. */
#include <pthread.h>
#include <string.h>

#include "audio.h"
#include "hp_g711.h"

#define JITTER_MAX (HP_RATE / 5) /* 200 ms */

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static hp_tone_gen tone_gen;
static int in_call;
static mic_sink sink;
static int16_t jitter[JITTER_MAX];
static size_t jit_len;
static float level, peak;


void audio_tone(hp_tone t) {
  pthread_mutex_lock(&mu);
  hp_tone_set(&tone_gen, t);
  pthread_mutex_unlock(&mu);
}

void audio_call(int on, mic_sink s) {
  pthread_mutex_lock(&mu);
  in_call = on;
  sink = on ? s : NULL;
  jit_len = 0;
  if (!on) level = 0;
  pthread_mutex_unlock(&mu);
}

void audio_play(const uint8_t *alaw, size_t n) {
  int16_t pcm[1024];
  if (n > 1024) n = 1024;
  hp_alaw_decode_buf(alaw, pcm, n);
  pthread_mutex_lock(&mu);
  if (in_call) {
    if (jit_len + n > JITTER_MAX) { /* too far behind: drop the oldest audio */
      size_t drop = jit_len + n - JITTER_MAX;
      memmove(jitter, jitter + drop, (jit_len - drop) * 2);
      jit_len -= drop;
    }
    memcpy(jitter + jit_len, pcm, n * 2);
    jit_len += n;
  }
  pthread_mutex_unlock(&mu);
}

float audio_level(void) {
  pthread_mutex_lock(&mu);
  float l = level;
  pthread_mutex_unlock(&mu);
  return l;
}

float audio_peak_level(void) {
  pthread_mutex_lock(&mu);
  float p = peak;
  pthread_mutex_unlock(&mu);
  return p;
}

/* One 20 ms step: mic frame in, earpiece frame out. */
void audio_step(const int16_t *mic, int16_t *ear) {
  mic_sink s = NULL;
  uint8_t alaw[HP_FRAME];
  pthread_mutex_lock(&mu);
  if (tone_gen.tone != HP_TONE_NONE) {
    hp_tone_fill(&tone_gen, ear, HP_FRAME);
  } else if (in_call) {
    size_t n = jit_len < HP_FRAME ? jit_len : HP_FRAME;
    memcpy(ear, jitter, n * 2);
    memset(ear + n, 0, (HP_FRAME - n) * 2);
    memmove(jitter, jitter + n, (jit_len - n) * 2);
    jit_len -= n;
    float l = hp_rms(ear, HP_FRAME);
    level = 0.8f * level + 0.2f * l;
    if (l > peak) peak = l;
  } else {
    memset(ear, 0, HP_FRAME * 2);
  }
  if (in_call) s = sink;
  pthread_mutex_unlock(&mu);
  if (s) {
    hp_alaw_encode_buf(mic, alaw, HP_FRAME);
    s(alaw, HP_FRAME);
  }
}

