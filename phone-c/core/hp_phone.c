#include "hp_phone.h"

#include <stdio.h>
#include <string.h>

static const char *NAMES[] = {"idle", "dialing", "calling", "ringing", "answering", "in_call", "ended"};

const char *hp_state_name(hp_state s) { return NAMES[s]; }

static void logf_(hp_phone *ph, const char *fmt, const char *a, const char *b) {
  char buf[256];
  snprintf(buf, sizeof buf, fmt, a ? a : "", b ? b : "");
  if (ph->p.log) ph->p.log(ph->p.ctx, buf);
}

static void set_state(hp_phone *ph, hp_state s) {
  if (s != ph->state) logf_(ph, "%s -> %s", NAMES[ph->state], NAMES[s]);
  ph->state = s;
}

static void send_simple(hp_phone *ph, const char *type, const char *call_id) {
  cJSON *m = cJSON_CreateObject();
  cJSON_AddStringToObject(m, "type", type);
  if (call_id) cJSON_AddStringToObject(m, "call_id", call_id);
  ph->p.send(ph->p.ctx, m);
}

static void set_call(hp_phone *ph, const char *id) {
  snprintf(ph->call_id, sizeof ph->call_id, "%s", id ? id : "");
}

void hp_phone_init(hp_phone *ph, const hp_ports *ports, const char *default_call, uint32_t dial_delay_ms) {
  memset(ph, 0, sizeof *ph);
  ph->p = *ports;
  snprintf(ph->default_call, sizeof ph->default_call, "%s", default_call ? default_call : "");
  ph->dial_delay_ms = dial_delay_ms;
}

void hp_phone_report_status(hp_phone *ph) {
  cJSON *m = cJSON_CreateObject();
  cJSON_AddStringToObject(m, "type", "status");
  cJSON_AddStringToObject(m, "state", NAMES[ph->state]);
  cJSON_AddBoolToObject(m, "off_hook", ph->off_hook);
  float lvl = ph->p.earpiece_level ? ph->p.earpiece_level(ph->p.ctx) : 0.0f;
  cJSON_AddNumberToObject(m, "audio_level", (double)((int)(lvl * 10000)) / 10000.0);
  ph->p.send(ph->p.ctx, m);
}

static void reset(hp_phone *ph) {
  ph->p.ringer(ph->p.ctx, 0);
  ph->p.tone(ph->p.ctx, HP_TONE_NONE);
  ph->p.media_stop(ph->p.ctx);
  ph->dial_at = 0;
  set_call(ph, NULL);
  set_state(ph, HP_IDLE);
}

/* The call is over but the handset may still be up: busy tone until hang-up. */
static void call_over(hp_phone *ph) {
  ph->p.ringer(ph->p.ctx, 0);
  ph->p.media_stop(ph->p.ctx);
  set_call(ph, NULL);
  if (ph->off_hook) {
    ph->p.tone(ph->p.ctx, HP_TONE_BUSY);
    set_state(ph, HP_ENDED);
  } else {
    ph->p.tone(ph->p.ctx, HP_TONE_NONE);
    set_state(ph, HP_IDLE);
  }
}

void hp_phone_hook(hp_phone *ph, int off_hook, uint32_t now) {
  if (off_hook == ph->off_hook) return;
  ph->off_hook = off_hook;
  logf_(ph, "handset %s%s", off_hook ? "lifted" : "hung up", NULL);
  if (off_hook) {
    if (ph->state == HP_RINGING) {
      ph->p.ringer(ph->p.ctx, 0);
      set_state(ph, HP_ANSWERING);
      send_simple(ph, "answer", ph->call_id);
    } else if (ph->state == HP_IDLE) {
      set_state(ph, HP_DIALING);
      ph->p.tone(ph->p.ctx, HP_TONE_DIAL);
      if (ph->default_call[0]) ph->dial_at = (now + ph->dial_delay_ms) | 1; /* never 0 */
    }
  } else {
    ph->dial_at = 0;
    if (ph->call_id[0] && (ph->state == HP_CALLING || ph->state == HP_IN_CALL || ph->state == HP_ANSWERING))
      send_simple(ph, "hangup", ph->call_id);
    if (ph->state != HP_RINGING) reset(ph);
  }
  hp_phone_report_status(ph);
}

void hp_phone_digit(hp_phone *ph, int digit) {
  char d[4];
  snprintf(d, sizeof d, "%d", digit);
  logf_(ph, "dialled %s (speed dial comes later)%s", d, NULL);
}

void hp_phone_tick(hp_phone *ph, uint32_t now) {
  if (ph->dial_at && (int32_t)(now - ph->dial_at) >= 0) {
    ph->dial_at = 0;
    if (ph->state == HP_DIALING && ph->off_hook) {
      cJSON *m = cJSON_CreateObject();
      cJSON_AddStringToObject(m, "type", "call");
      cJSON_AddStringToObject(m, "to", ph->default_call);
      ph->p.send(ph->p.ctx, m);
    }
  }
}

static const char *str(const cJSON *msg, const char *key) {
  const cJSON *v = cJSON_GetObjectItemCaseSensitive(msg, key);
  return cJSON_IsString(v) ? v->valuestring : NULL;
}

static int truthy(const cJSON *msg, const char *key) {
  const cJSON *v = cJSON_GetObjectItemCaseSensitive(msg, key);
  return cJSON_IsTrue(v);
}

static int is_this_call(hp_phone *ph, const char *call_id) {
  return call_id && ph->call_id[0] && strcmp(call_id, ph->call_id) == 0;
}

/* Only peer-to-peer media is possible here. */
static int media_ok(hp_phone *ph, const cJSON *msg) {
  const char *media = str(msg, "media");
  if (media && strcmp(media, "p2p") == 0) return 1;
  logf_(ph, "server offered media '%s'; this phone only does p2p", media ? media : "livekit", NULL);
  return 0;
}

void hp_phone_message(hp_phone *ph, const cJSON *msg, uint32_t now) {
  (void)now;
  const char *t = str(msg, "type");
  const char *call_id = str(msg, "call_id");
  if (!t) return;
  if (strcmp(t, "welcome") == 0) {
    logf_(ph, "joined household '%s'", str(msg, "household"), NULL);
    hp_phone_report_status(ph);
    return;
  } else if (strcmp(t, "ring") == 0) {
    if (ph->state == HP_IDLE && !ph->off_hook) {
      set_call(ph, call_id);
      set_state(ph, HP_RINGING);
      ph->p.ringer(ph->p.ctx, 1);
      const cJSON *from = cJSON_GetObjectItemCaseSensitive(msg, "from");
      logf_(ph, "incoming call from %s%s", from ? str(from, "name") : "?", NULL);
    } else {
      send_simple(ph, "hangup", call_id); /* busy: let other phones answer */
    }
  } else if (strcmp(t, "calling") == 0) {
    if (ph->state != HP_DIALING || !ph->off_hook) {
      send_simple(ph, "hangup", call_id);
      return;
    }
    set_call(ph, call_id);
    set_state(ph, HP_CALLING);
    ph->p.tone(ph->p.ctx, HP_TONE_RINGBACK);
  } else if (strcmp(t, "answered") == 0 && is_this_call(ph, call_id)) {
    ph->p.tone(ph->p.ctx, HP_TONE_NONE);
    if (!media_ok(ph, msg)) {
      send_simple(ph, "hangup", ph->call_id);
      call_over(ph);
    } else {
      set_state(ph, HP_IN_CALL);
      ph->p.media_start(ph->p.ctx, truthy(msg, "offer"));
    }
  } else if (strcmp(t, "join") == 0 && is_this_call(ph, call_id)) {
    if (!ph->off_hook) {
      send_simple(ph, "hangup", call_id);
      reset(ph);
    } else if (!media_ok(ph, msg)) {
      send_simple(ph, "hangup", ph->call_id);
      call_over(ph);
    } else {
      set_state(ph, HP_IN_CALL);
      ph->p.media_start(ph->p.ctx, truthy(msg, "offer"));
    }
  } else if (strcmp(t, "signal") == 0 && is_this_call(ph, call_id)) {
    const char *sdp = str(msg, "sdp"), *kind = str(msg, "sdp_type");
    if (sdp && kind) ph->p.media_remote(ph->p.ctx, kind, sdp);
    return; /* no status report for signalling */
  } else if (strcmp(t, "stop_ring") == 0 && is_this_call(ph, call_id)) {
    ph->p.ringer(ph->p.ctx, 0);
    if (ph->off_hook) call_over(ph); /* lifted just as someone else answered */
    else reset(ph);
  } else if (strcmp(t, "ended") == 0 && (is_this_call(ph, call_id) || ph->state == HP_DIALING)) {
    logf_(ph, "call ended: %s%s", str(msg, "reason"), NULL);
    call_over(ph);
  } else if (strcmp(t, "mock_hook") == 0) {
    if (ph->p.mock_hook) ph->p.mock_hook(ph->p.ctx, truthy(msg, "off_hook"));
    return;
  } else if (strcmp(t, "error") == 0) {
    logf_(ph, "server: %s%s", str(msg, "message"), NULL);
    return;
  } else {
    return;
  }
  hp_phone_report_status(ph);
}

void hp_phone_local_sdp(hp_phone *ph, const char *sdp_type, const char *sdp) {
  if (!ph->call_id[0]) return;
  cJSON *m = cJSON_CreateObject();
  cJSON_AddStringToObject(m, "type", "signal");
  cJSON_AddStringToObject(m, "call_id", ph->call_id);
  cJSON_AddStringToObject(m, "sdp_type", sdp_type);
  cJSON_AddStringToObject(m, "sdp", sdp);
  ph->p.send(ph->p.ctx, m);
}

void hp_phone_media_failed(hp_phone *ph) {
  if (ph->state != HP_IN_CALL) return;
  logf_(ph, "call audio connection failed%s%s", NULL, NULL);
  send_simple(ph, "hangup", ph->call_id);
  call_over(ph);
  hp_phone_report_status(ph);
}

void hp_phone_disconnected(hp_phone *ph) {
  ph->dial_at = 0;
  if (ph->state == HP_RINGING || ph->state == HP_CALLING || ph->state == HP_IN_CALL || ph->state == HP_ANSWERING)
    call_over(ph);
}
