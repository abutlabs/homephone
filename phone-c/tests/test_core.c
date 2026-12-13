/* Unit tests for the portable core: run with ctest, or ./test_core. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "hp_g711.h"
#include "hp_ident.h"
#include "hp_line.h"
#include "hp_phone.h"
#include "hp_tones.h"

static int failures;
#define CHECK(c)                                                    \
  do {                                                              \
    if (!(c)) {                                                     \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);  \
      failures++;                                                   \
    }                                                               \
  } while (0)

static void test_g711(void) {
  /* A-law round trip stays within its quantisation step. */
  for (int v = -32768; v < 32768; v += 97) {
    int16_t back = hp_alaw_decode(hp_alaw_encode((int16_t)v));
    int err = abs(back - v), step = abs(v) / 16 + 16;
    CHECK(err <= step);
  }
  CHECK(hp_alaw_encode(0) == 0xD5);
  int16_t s[HP_FRAME];
  hp_tone_gen g = {HP_TONE_DIAL, 0};
  hp_tone_fill(&g, s, HP_FRAME);
  float r = hp_rms(s, HP_FRAME);
  CHECK(r > 0.2f && r < 0.22f); /* 0.3 amplitude sine: rms 0.212 */
}

static void test_tones(void) {
  static int16_t buf[HP_RATE]; /* static: 16 KB is too big for a small task stack */
  hp_tone_gen g = {0};
  hp_tone_set(&g, HP_TONE_BUSY); /* 0.5 s on, 0.5 s off */
  hp_tone_fill(&g, buf, HP_RATE);
  CHECK(hp_rms(buf + 1000, 2000) > 0.1f);
  CHECK(hp_rms(buf + 4500, 3000) == 0.0f);
  hp_tone_set(&g, HP_TONE_NONE);
  hp_tone_fill(&g, buf, 100);
  CHECK(hp_rms(buf, 100) == 0.0f);
}

static void test_ident(void) {
  /* Vector from substrate-interface: Keypair.create_from_seed(bytes(range(32)), ED25519, ss58 0). */
  uint8_t seed[32];
  for (int i = 0; i < 32; i++) seed[i] = (uint8_t)i;
  hp_ident id;
  hp_ident_from_seed(&id, seed);
  char pub[65];
  hp_hex(id.public_key, 32, pub);
  CHECK(strcmp(pub, "03a107bff3ce10be1d70dd18e74bc09967e4d6309ba50d5f1ddc8664125531b8") == 0);
  CHECK(strcmp(id.address, "15kypVvwBLVS1eFtT9tb2ZS2HLXLbsy5iZaddcFzRrm5izi") == 0);
  char sig[131];
  hp_ident_sign_hello(&id, "abc", sig);
  CHECK(strcmp(sig, "0xb5898147a19b613b93f56948a311689e57cb83cd422e6e0950bd875262327e1a"
                    "e44e5e53b38b4f71b18cb3e8b2bfacb4e4d694a331227896340028203ba39906") == 0);
  uint8_t back[32];
  CHECK(hp_unhex(pub, back, 32) == 0 && memcmp(back, id.public_key, 32) == 0);
}

/* Feeds a level for ms milliseconds in 2 ms steps; returns the last event seen. */
static hp_hook_event feed(hp_hook_dec *d, int level, uint32_t *t, uint32_t ms, int *digit, int *events) {
  hp_hook_event last = HP_HOOK_NONE;
  for (uint32_t i = 0; i < ms; i += 2) {
    *t += 2;
    hp_hook_event e = hp_hook_feed(d, level, *t, digit);
    if (e != HP_HOOK_NONE) {
      last = e;
      if (events) (*events)++;
    }
  }
  return last;
}

static void test_hook(void) {
  hp_hook_dec d;
  uint32_t t = 1000;
  int digit = -1, n = 0;
  hp_hook_init(&d, 0, t);
  CHECK(feed(&d, 0, &t, 100, &digit, &n) == HP_HOOK_NONE);
  CHECK(feed(&d, 1, &t, 100, &digit, &n) == HP_HOOK_LIFTED);
  /* A 4 ms glitch is ignored. */
  n = 0;
  feed(&d, 0, &t, 4, &digit, &n);
  feed(&d, 1, &t, 400, &digit, &n);
  CHECK(n == 0);
  /* Rotary dial "3": three breaks of 60 ms, makes of 40 ms, then a pause. */
  for (int i = 0; i < 3; i++) {
    feed(&d, 0, &t, 60, &digit, &n);
    feed(&d, 1, &t, 40, &digit, &n);
  }
  CHECK(feed(&d, 1, &t, 400, &digit, NULL) == HP_HOOK_DIGIT);
  CHECK(digit == 3);
  /* "0" is ten pulses. */
  for (int i = 0; i < 10; i++) {
    feed(&d, 0, &t, 60, &digit, NULL);
    feed(&d, 1, &t, 40, &digit, NULL);
  }
  CHECK(feed(&d, 1, &t, 400, &digit, NULL) == HP_HOOK_DIGIT && digit == 0);
  /* Hanging up: a break longer than 500 ms, reported once. */
  n = 0;
  CHECK(feed(&d, 0, &t, 300, &digit, &n) == HP_HOOK_NONE);
  CHECK(feed(&d, 0, &t, 400, &digit, &n) == HP_HOOK_HUNG_UP);
  CHECK(n == 1 && !d.off_hook);
}

static void test_ring(void) {
  hp_ring r;
  hp_ring_init(&r);
  hp_ring_step(&r, 0);
  CHECK(r.rm == 0 && r.fr == 1);
  hp_ring_start(&r, 100);
  int rm_ms = 0, toggles = 0, last_fr = 1;
  for (uint32_t t = 100; t < 100 + 10000; t++) { /* two full cycles, 1 ms steps */
    hp_ring_step(&r, t);
    rm_ms += r.rm;
    if (r.fr != last_fr) toggles++;
    last_fr = r.fr;
    if (!r.rm) CHECK(r.fr == 1); /* F/R is high whenever RM is low */
  }
  CHECK(rm_ms <= 10000 * 33 / 100); /* datasheet: RM high at most 33% */
  CHECK(rm_ms >= 2000);
  CHECK(toggles >= 90 && toggles <= 102); /* 25 Hz: 50 edges per second of ringing */
  /* Stopping mid-ring: F/R goes high at once, RM drops 50 ms later. */
  hp_ring_step(&r, 10500);
  CHECK(r.rm == 1);
  hp_ring_stop(&r, 10500);
  hp_ring_step(&r, 10501);
  CHECK(r.fr == 1 && r.rm == 1);
  hp_ring_step(&r, 10560);
  CHECK(r.fr == 1 && r.rm == 0);
}

/* The guard: the correct cadence never trips it, however long it rings; a
 * caller that restarts ringing too often trips it, and RM then stays low. */
static void test_ring_guard(void) {
  hp_ring r;
  hp_ring_init(&r);
  hp_ring_start(&r, 0);
  for (uint32_t t = 0; t < 120000; t += 2) hp_ring_step(&r, t);
  CHECK(!r.tripped);

  /* Restart every 1.5 s (rings 1 s of every 1.5 s, 67%): trips within 10 s. */
  hp_ring_init(&r);
  int tripped_at = -1;
  for (uint32_t t = 0; t < 12000; t += 2) {
    uint32_t p = t % 1500;
    if (p == 0) hp_ring_start(&r, t);
    if (p == 1200) hp_ring_stop(&r, t);
    hp_ring_step(&r, t);
    if (r.tripped && tripped_at < 0) tripped_at = (int)t;
    if (r.tripped) CHECK(r.rm == 0 && r.fr == 1);
  }
  CHECK(tripped_at > 0 && tripped_at < 10000);

  /* Stop and restart 20 ms apart, so RM never drops: trips after 2 s high. */
  hp_ring_init(&r);
  tripped_at = -1;
  for (uint32_t t = 0; t < 4000; t += 2) {
    uint32_t p = t % 1020;
    if (p == 0) hp_ring_start(&r, t);
    if (p == 1000) hp_ring_stop(&r, t);
    hp_ring_step(&r, t);
    if (r.tripped && tripped_at < 0) tripped_at = (int)t;
  }
  CHECK(tripped_at >= 2000 && tripped_at <= 2100);
}

/* ---- the state machine, with fake ports ---------------------------------- */

static char sent[16][512];
static int nsent;
static hp_tone tone;
static int ringer, media_on, media_offerer, media_remote_n;

static void f_send(void *c, cJSON *m) {
  (void)c;
  char *s = cJSON_PrintUnformatted(m);
  cJSON_Delete(m);
  if (nsent < 16) snprintf(sent[nsent++], 512, "%s", s);
  free(s);
}
static void f_tone(void *c, hp_tone t) { (void)c; tone = t; }
static void f_ringer(void *c, int on) { (void)c; ringer = on; }
static void f_start(void *c, int off) { (void)c; media_on = 1; media_offerer = off; }
static void f_remote(void *c, const char *k, const char *s) { (void)c; (void)k; (void)s; media_remote_n++; }
static void f_stop(void *c) { (void)c; media_on = 0; }

static int sent_type(const char *type) {
  char needle[64];
  snprintf(needle, sizeof needle, "\"type\":\"%s\"", type);
  for (int i = 0; i < nsent; i++)
    if (strstr(sent[i], needle)) return 1;
  return 0;
}

static void msg(hp_phone *ph, const char *json) {
  cJSON *m = cJSON_Parse(json);
  hp_phone_message(ph, m, 0);
  cJSON_Delete(m);
}

static void test_phone(void) {
  hp_ports p = {f_send, f_tone, f_ringer, f_start, f_remote, f_stop, NULL, NULL, NULL, NULL};
  hp_phone ph;
  hp_phone_init(&ph, &p, "laptop", 1500);

  /* Outgoing: lift, dial tone, auto-dial after 1.5 s, ringback, answered. */
  nsent = 0;
  hp_phone_hook(&ph, 1, 1000);
  CHECK(ph.state == HP_DIALING && tone == HP_TONE_DIAL);
  hp_phone_tick(&ph, 2000);
  CHECK(!sent_type("call"));
  hp_phone_tick(&ph, 2600);
  CHECK(sent_type("call") && strstr(sent[nsent - 1], "\"to\":\"laptop\""));
  msg(&ph, "{\"type\":\"calling\",\"call_id\":\"c1\",\"to\":\"laptop\"}");
  CHECK(ph.state == HP_CALLING && tone == HP_TONE_RINGBACK);
  msg(&ph, "{\"type\":\"answered\",\"call_id\":\"c1\",\"by\":\"Laptop\",\"media\":\"p2p\",\"offer\":true}");
  CHECK(ph.state == HP_IN_CALL && tone == HP_TONE_NONE && media_on && media_offerer);
  hp_phone_local_sdp(&ph, "offer", "v=0");
  CHECK(strstr(sent[nsent - 1], "\"type\":\"signal\"") && strstr(sent[nsent - 1], "\"sdp_type\":\"offer\""));
  msg(&ph, "{\"type\":\"signal\",\"call_id\":\"c1\",\"sdp_type\":\"answer\",\"sdp\":\"v=0\"}");
  CHECK(media_remote_n == 1);
  msg(&ph, "{\"type\":\"signal\",\"call_id\":\"other\",\"sdp_type\":\"answer\",\"sdp\":\"v=0\"}");
  CHECK(media_remote_n == 1); /* not for this call */
  /* Far end hangs up: busy tone until we hang up. */
  msg(&ph, "{\"type\":\"ended\",\"call_id\":\"c1\",\"reason\":\"hung_up\"}");
  CHECK(ph.state == HP_ENDED && tone == HP_TONE_BUSY && !media_on);
  hp_phone_hook(&ph, 0, 9000);
  CHECK(ph.state == HP_IDLE && tone == HP_TONE_NONE);

  /* Hanging up during the dial tone cancels the call. */
  nsent = 0;
  hp_phone_hook(&ph, 1, 10000);
  hp_phone_hook(&ph, 0, 10500);
  hp_phone_tick(&ph, 13000);
  CHECK(!sent_type("call") && ph.state == HP_IDLE);

  /* Incoming: ring, lift to answer, join as the answerer. */
  nsent = 0;
  msg(&ph, "{\"type\":\"ring\",\"call_id\":\"c2\",\"from\":{\"name\":\"Laptop\",\"household\":\"laptop\"}}");
  CHECK(ph.state == HP_RINGING && ringer == 1);
  hp_phone_hook(&ph, 1, 20000);
  CHECK(ph.state == HP_ANSWERING && ringer == 0 && sent_type("answer"));
  msg(&ph, "{\"type\":\"join\",\"call_id\":\"c2\",\"media\":\"p2p\",\"offer\":false}");
  CHECK(ph.state == HP_IN_CALL && media_on && !media_offerer);
  nsent = 0;
  hp_phone_hook(&ph, 0, 30000);
  CHECK(ph.state == HP_IDLE && sent_type("hangup") && !media_on);

  /* Busy: a ring while the handset is up is declined. */
  hp_phone_hook(&ph, 1, 40000);
  nsent = 0;
  msg(&ph, "{\"type\":\"ring\",\"call_id\":\"c3\",\"from\":{\"name\":\"x\"}}");
  CHECK(sent_type("hangup") && ph.state == HP_DIALING && ringer == 0);
  hp_phone_hook(&ph, 0, 40100);

  /* Answered elsewhere while ringing: stop the bell, back to idle. */
  msg(&ph, "{\"type\":\"ring\",\"call_id\":\"c4\",\"from\":{\"name\":\"x\"}}");
  msg(&ph, "{\"type\":\"stop_ring\",\"call_id\":\"c4\",\"reason\":\"answered_elsewhere\"}");
  CHECK(ph.state == HP_IDLE && ringer == 0);

  /* LiveKit-only media is refused cleanly. */
  msg(&ph, "{\"type\":\"ring\",\"call_id\":\"c5\",\"from\":{\"name\":\"x\"}}");
  hp_phone_hook(&ph, 1, 50000);
  nsent = 0;
  msg(&ph, "{\"type\":\"join\",\"call_id\":\"c5\",\"url\":\"ws://lk\",\"token\":\"t\"}");
  CHECK(sent_type("hangup") && ph.state == HP_ENDED && !media_on);
  hp_phone_hook(&ph, 0, 50500);

  /* Losing the server mid-call drops the call. */
  msg(&ph, "{\"type\":\"ring\",\"call_id\":\"c6\",\"from\":{\"name\":\"x\"}}");
  hp_phone_disconnected(&ph);
  CHECK(ph.state == HP_IDLE && ringer == 0);
}

int main(void) {
  test_g711();
  test_tones();
  test_ident();
  test_hook();
  test_ring();
  test_ring_guard();
  test_phone();
  if (failures) {
    fprintf(stderr, "%d check(s) failed\n", failures);
    return 1;
  }
  printf("core tests passed\n");
  return 0;
}
