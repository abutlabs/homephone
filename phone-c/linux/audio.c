#include "audio.h"

#include <ctype.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#include "hp_g711.h"

#ifdef HP_HAVE_ALSA
#include <alsa/asoundlib.h>
#endif

static pthread_t thread;
static atomic_int running;
static int mock;
static hp_tone_gen pips = {HP_TONE_PIPS, 0};

#ifdef HP_HAVE_ALSA
static snd_pcm_t *pcm_out, *pcm_in;
static char device[64];
#endif

static void *mock_loop(void *arg) {
  (void)arg;
  int16_t mic[HP_FRAME], ear[HP_FRAME];
  struct timespec next;
  clock_gettime(CLOCK_MONOTONIC, &next);
  while (running) {
    hp_tone_fill(&pips, mic, HP_FRAME);
    audio_step(mic, ear);
    next.tv_nsec += 20 * 1000000L;
    if (next.tv_nsec >= 1000000000L) {
      next.tv_sec++;
      next.tv_nsec -= 1000000000L;
    }
    clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, NULL);
  }
  return NULL;
}

#ifdef HP_HAVE_ALSA
/* "USB Audio" -> "plughw:1,0": the first card whose name contains the hint.
 * A hint that already looks like an ALSA device name is used as is. */
static int find_card(const char *hint, char *out, size_t n) {
  if (!hint || !*hint) hint = "USB";
  if (strchr(hint, ':') || strcmp(hint, "default") == 0) {
    snprintf(out, n, "%s", hint);
    return 0;
  }
  int card = -1;
  while (snd_card_next(&card) == 0 && card >= 0) {
    char *name = NULL, *longname = NULL;
    snd_card_get_name(card, &name);
    snd_card_get_longname(card, &longname);
    int match = (name && strcasestr(name, hint)) || (longname && strcasestr(longname, hint));
    free(name);
    free(longname);
    if (match) {
      snprintf(out, n, "plughw:%d,0", card);
      return 0;
    }
  }
  return -1;
}

static int open_pcm(snd_pcm_t **pcm, snd_pcm_stream_t dir) {
  int err = snd_pcm_open(pcm, device, dir, 0);
  if (err < 0) {
    fprintf(stderr, "audio: can't open %s: %s\n", device, snd_strerror(err));
    return -1;
  }
  /* 8 kHz mono, 20 ms periods, 80 ms buffer. */
  err = snd_pcm_set_params(*pcm, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 1, HP_RATE, 1, 80000);
  if (err < 0) {
    fprintf(stderr, "audio: %s: %s\n", device, snd_strerror(err));
    return -1;
  }
  return 0;
}

static void *alsa_loop(void *arg) {
  (void)arg;
  int16_t mic[HP_FRAME], ear[HP_FRAME];
  memset(ear, 0, sizeof ear);
  /* A little silence first, so playback never runs dry. */
  snd_pcm_writei(pcm_out, ear, HP_FRAME);
  snd_pcm_writei(pcm_out, ear, HP_FRAME);
  snd_pcm_start(pcm_in);
  while (running) {
    snd_pcm_sframes_t r = snd_pcm_readi(pcm_in, mic, HP_FRAME);
    if (r < 0) {
      snd_pcm_recover(pcm_in, (int)r, 1);
      snd_pcm_start(pcm_in);
      continue;
    }
    if (r < HP_FRAME) memset(mic + r, 0, (size_t)(HP_FRAME - r) * 2);
    audio_step(mic, ear);
    snd_pcm_sframes_t w = snd_pcm_writei(pcm_out, ear, HP_FRAME);
    if (w < 0) {
      snd_pcm_recover(pcm_out, (int)w, 1);
      snd_pcm_writei(pcm_out, ear, HP_FRAME);
    }
  }
  return NULL;
}
#endif

int audio_start(const char *hint, int use_mock) {
  mock = use_mock;
  running = 1;
  if (mock) return pthread_create(&thread, NULL, mock_loop, NULL);
#ifdef HP_HAVE_ALSA
  if (find_card(hint, device, sizeof device) != 0) {
    fprintf(stderr, "audio: no sound card matching '%s'. List them with: aplay -l\n", hint);
    return -1;
  }
  fprintf(stderr, "audio: handset on %s\n", device);
  if (open_pcm(&pcm_out, SND_PCM_STREAM_PLAYBACK) || open_pcm(&pcm_in, SND_PCM_STREAM_CAPTURE)) return -1;
  return pthread_create(&thread, NULL, alsa_loop, NULL);
#else
  (void)hint;
  fprintf(stderr, "audio: built without ALSA; use --mock audio\n");
  return -1;
#endif
}

void audio_stop(void) {
  if (!running) return;
  running = 0;
  pthread_join(thread, NULL);
#ifdef HP_HAVE_ALSA
  if (pcm_in) snd_pcm_close(pcm_in);
  if (pcm_out) snd_pcm_close(pcm_out);
  pcm_in = pcm_out = NULL;
#endif
}
