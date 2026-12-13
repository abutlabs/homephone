#include "media.h"

#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "audio.h"
#include "events.h"
#include "peer.h"

static char stun[256];
static PeerConnection *pc;
static pthread_t thread;
static atomic_int running, reported;
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER; /* libpeer isn't thread-safe */
static const char *pending_kind; /* the SDP type the next onicecandidate carries */

int media_init(const char *stun_url) {
  snprintf(stun, sizeof stun, "%s", stun_url ? stun_url : "");
  return peer_init();
}

static void on_audio(uint8_t *data, size_t size, void *ud) {
  (void)ud;
  audio_play(data, size);
}

static void on_sdp(char *sdp, void *ud) {
  (void)ud;
  events_post(EV_LOCAL_SDP, 0, pending_kind, sdp);
}

static void on_state(PeerConnectionState state, void *ud) {
  (void)ud;
  fprintf(stderr, "webrtc: %s\n", peer_connection_state_to_string(state));
  if (state == PEER_CONNECTION_CONNECTED) {
    events_post(EV_MEDIA_CONNECTED, 0, NULL, NULL);
  } else if ((state == PEER_CONNECTION_FAILED || state == PEER_CONNECTION_DISCONNECTED) && !reported) {
    reported = 1;
    events_post(EV_MEDIA_FAILED, 0, NULL, NULL);
  }
}

static void mic(const uint8_t *alaw, size_t n) {
  pthread_mutex_lock(&mu);
  if (pc) peer_connection_send_audio(pc, alaw, n);
  pthread_mutex_unlock(&mu);
}

static void *loop(void *arg) {
  (void)arg;
  while (running) {
    pthread_mutex_lock(&mu);
    if (pc) peer_connection_loop(pc);
    pthread_mutex_unlock(&mu);
    usleep(1000);
  }
  return NULL;
}

void media_start(int offerer) {
  media_stop();
  PeerConfiguration config;
  memset(&config, 0, sizeof config);
  if (stun[0]) config.ice_servers[0].urls = stun;
  config.audio_codec = CODEC_PCMA;
  config.video_codec = CODEC_NONE;
  config.datachannel = DATA_CHANNEL_NONE;
  config.onaudiotrack = on_audio;
  pthread_mutex_lock(&mu);
  pc = peer_connection_create(&config);
  peer_connection_onicecandidate(pc, on_sdp);
  peer_connection_oniceconnectionstatechange(pc, on_state);
  reported = 0;
  if (offerer) {
    pending_kind = "offer";
    peer_connection_create_offer(pc); /* calls on_sdp */
  }
  pthread_mutex_unlock(&mu);
  running = 1;
  pthread_create(&thread, NULL, loop, NULL);
  audio_call(1, mic);
  fprintf(stderr, "webrtc: started (%s)\n", offerer ? "we offer" : "waiting for their offer");
}

void media_remote(const char *kind, const char *sdp) {
  pthread_mutex_lock(&mu);
  if (pc) {
    if (strcmp(kind, "offer") == 0) {
      peer_connection_set_remote_description(pc, sdp, SDP_TYPE_OFFER);
      pending_kind = "answer";
      peer_connection_create_answer(pc); /* calls on_sdp */
    } else {
      peer_connection_set_remote_description(pc, sdp, SDP_TYPE_ANSWER);
    }
  }
  pthread_mutex_unlock(&mu);
}

void media_stop(void) {
  audio_call(0, NULL);
  if (running) {
    running = 0;
    pthread_join(thread, NULL);
  }
  pthread_mutex_lock(&mu);
  if (pc) {
    peer_connection_close(pc);
    peer_connection_destroy(pc);
    pc = NULL;
    fprintf(stderr, "webrtc: closed\n");
  }
  pthread_mutex_unlock(&mu);
}
