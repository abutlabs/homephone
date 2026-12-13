/* The phone's behaviour, the same state machine as the Python phone
 * (src/homephone/phone/controller.py):
 *
 *   idle --lift--> dialing --(auto-dial)--> calling --answered--> in_call
 *   idle --ring--> ringing --lift--> answering --join--> in_call
 *   in_call --far end hangs up--> ended (busy tone until you hang up)
 *   any off-hook state --hang up--> idle
 *
 * Differences from the Python phone: call audio is peer to peer WebRTC
 * (media "p2p") instead of LiveKit, so after "answered" or "join" the two
 * ends swap an SDP offer and answer through the ringing server ("signal").
 *
 * The core never touches hardware or sockets. The platform hands it events
 * (hook, server messages, time) and it acts through hp_ports. Everything here
 * runs on one thread. */
#ifndef HP_PHONE_H
#define HP_PHONE_H

#include <stdint.h>

#include "cJSON.h"
#include "hp_tones.h"

typedef enum {
  HP_IDLE = 0,
  HP_DIALING,
  HP_CALLING,
  HP_RINGING,
  HP_ANSWERING,
  HP_IN_CALL,
  HP_ENDED,
} hp_state;

typedef struct {
  /* Send a message to the ringing server. Takes ownership of msg, which
   * already holds "type". */
  void (*send)(void *ctx, cJSON *msg);
  void (*tone)(void *ctx, hp_tone t);
  void (*ringer)(void *ctx, int on);
  /* Start call audio. offerer: create the WebRTC offer. */
  void (*media_start)(void *ctx, int offerer);
  /* The far end's SDP (sdp_type "offer" or "answer"). */
  void (*media_remote)(void *ctx, const char *sdp_type, const char *sdp);
  void (*media_stop)(void *ctx);
  float (*earpiece_level)(void *ctx); /* loudness of what we hear, 0..1 */
  void (*mock_hook)(void *ctx, int off_hook); /* may be NULL */
  void (*log)(void *ctx, const char *msg);
  void *ctx;
} hp_ports;

typedef struct {
  hp_state state;
  int off_hook;
  char call_id[64];
  char default_call[64];
  uint32_t dial_delay_ms;
  uint32_t dial_at; /* 0 = no auto-dial pending */
  hp_ports p;
} hp_phone;

const char *hp_state_name(hp_state s);

void hp_phone_init(hp_phone *ph, const hp_ports *ports, const char *default_call, uint32_t dial_delay_ms);
void hp_phone_hook(hp_phone *ph, int off_hook, uint32_t now);
void hp_phone_digit(hp_phone *ph, int digit);
void hp_phone_message(hp_phone *ph, const cJSON *msg, uint32_t now);
void hp_phone_disconnected(hp_phone *ph);
void hp_phone_tick(hp_phone *ph, uint32_t now);
/* Our own SDP is ready: pass it to the far end. */
void hp_phone_local_sdp(hp_phone *ph, const char *sdp_type, const char *sdp);
/* The WebRTC connection failed or closed by itself. */
void hp_phone_media_failed(hp_phone *ph);
void hp_phone_report_status(hp_phone *ph);

#endif
