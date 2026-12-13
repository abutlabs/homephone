/* homephone-c: the phone program in C, for Linux (Raspberry Pi).
 *
 * Same settings as the Python phone (environment variables from .env, or
 * flags), so the two can be swapped on one SD card:
 *
 *   HOMEPHONE_SERVER         ws://<laptop>:8080/ws
 *   HOMEPHONE_PHONE_NAME     Kitchen phone
 *   HOMEPHONE_HOUSEHOLD      household to join (if the server auto-enrolls)
 *   HOMEPHONE_DEFAULT_CALL   household to ring when the handset is lifted
 *   HOMEPHONE_MOCK           all, or a comma list of hook,audio,ringer
 *   HOMEPHONE_HOOK_PIN       17
 *   HOMEPHONE_OFF_HOOK_WHEN  open (pin high = lifted, the AG1171) or closed
 *   HOMEPHONE_HANDSET_DEVICE part of the sound card's name, e.g. "USB Audio"
 *   HOMEPHONE_RINGER         line (AG1171 bell, default) or mock
 *   HOMEPHONE_RM_PIN, HOMEPHONE_FR_PIN   27, 22
 *   HOMEPHONE_GPIOCHIP       /dev/gpiochip0
 *   HOMEPHONE_STUN           stun:stun.l.google.com:19302 ("" for none)
 *   HOMEPHONE_C_KEYFILE      ~/.config/homephone/device-key-c.json
 */
#include <errno.h>
#include <fcntl.h>
#include <getopt.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/random.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "audio.h"
#include "cJSON.h"
#include "events.h"
#include "hp_ident.h"
#include "hp_phone.h"
#include "line.h"
#include "media.h"
#include "ws.h"

#define VERSION "0.1.0"

static struct {
  const char *server, *name, *household, *call, *mock, *handset, *ringer, *chip, *stun, *keyfile;
  int hook_pin, rm_pin, fr_pin, off_hook_high;
  double auto_answer, hangup_after;
  int verbose, show_identity;
} opt;

static hp_ws ws = {.fd = -1};
static hp_phone phone;
static hp_ident ident;
static volatile sig_atomic_t quit;
static int mock_hook;
static uint32_t lift_at, hangup_at; /* mock helpers for tests */

static uint32_t now_ms(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static void logmsg(const char *fmt, ...) {
  char t[16];
  time_t now = time(NULL);
  strftime(t, sizeof t, "%H:%M:%S", localtime(&now));
  fprintf(stderr, "%s homephone-c ", t);
  va_list ap;
  va_start(ap, fmt);
  vfprintf(stderr, fmt, ap);
  va_end(ap);
  fputc('\n', stderr);
}

static const char *env(const char *k, const char *def) {
  const char *v = getenv(k);
  return v ? v : def;
}

static int mocked(const char *part) {
  if (!opt.mock || !*opt.mock) return 0;
  if (strstr(opt.mock, "all")) return 1;
  return strstr(opt.mock, part) != NULL;
}

/* ---- the device key ------------------------------------------------------ */

static int load_or_create_key(const char *path) {
  uint8_t seed[32];
  FILE *f = fopen(path, "r");
  if (f) {
    char buf[1024];
    size_t n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    cJSON *j = cJSON_Parse(buf);
    cJSON *s = cJSON_GetObjectItemCaseSensitive(j, "seed");
    int ok = cJSON_IsString(s) && hp_unhex(s->valuestring, seed, 32) == 0;
    cJSON_Delete(j);
    if (!ok) {
      logmsg("%s is not a valid key file", path);
      return -1;
    }
    hp_ident_from_seed(&ident, seed);
    return 0;
  }
  if (getrandom(seed, 32, 0) != 32) return -1;
  hp_ident_from_seed(&ident, seed);
  /* mkdir -p the folder */
  char dir[512];
  snprintf(dir, sizeof dir, "%s", path);
  for (char *p = dir + 1; *p; p++) {
    if (*p == '/') {
      *p = 0;
      mkdir(dir, 0700);
      *p = '/';
    }
  }
  char hex[65];
  hp_hex(seed, 32, hex);
  cJSON *j = cJSON_CreateObject();
  cJSON_AddNumberToObject(j, "version", 1);
  cJSON_AddStringToObject(j, "name", opt.name);
  cJSON_AddStringToObject(j, "address", ident.address);
  cJSON_AddStringToObject(j, "crypto", "ed25519");
  cJSON_AddStringToObject(j, "seed", hex);
  char *text = cJSON_Print(j);
  cJSON_Delete(j);
  /* 0600 from the start: the secret is never readable by others. */
  int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
  int ok = fd >= 0 && write(fd, text, strlen(text)) == (ssize_t)strlen(text);
  if (fd >= 0) close(fd);
  free(text);
  if (!ok) {
    logmsg("can't write %s: %s", path, strerror(errno));
    return -1;
  }
  logmsg("created device account in %s", path);
  return 0;
}

/* ---- ports: what the phone core can do ----------------------------------- */

static void p_send(void *ctx, cJSON *msg) {
  (void)ctx;
  char *text = cJSON_PrintUnformatted(msg);
  cJSON_Delete(msg);
  if (ws.fd >= 0) ws_send_text(&ws, text);
  free(text);
}
static void p_tone(void *ctx, hp_tone t) { (void)ctx; audio_tone(t); }
static void p_ringer(void *ctx, int on) {
  (void)ctx;
  line_ring(on);
  if (on && opt.auto_answer > 0 && mock_hook) lift_at = (now_ms() + (uint32_t)(opt.auto_answer * 1000)) | 1;
}
static void p_media_start(void *ctx, int offerer) {
  (void)ctx;
  media_start(offerer);
  if (opt.hangup_after > 0 && mock_hook) hangup_at = (now_ms() + (uint32_t)(opt.hangup_after * 1000)) | 1;
}
static void p_media_remote(void *ctx, const char *k, const char *sdp) { (void)ctx; media_remote(k, sdp); }
static void p_media_stop(void *ctx) { (void)ctx; media_stop(); }
static float p_level(void *ctx) { (void)ctx; return audio_level(); }
static void p_mock_hook(void *ctx, int off) {
  (void)ctx;
  if (mock_hook) line_mock_hook(off);
}
static void p_log(void *ctx, const char *m) { (void)ctx; logmsg("%s", m); }

/* ---- the ringing server -------------------------------------------------- */

static int authed;

static void on_text(const char *text, size_t n, void *ud) {
  (void)n;
  (void)ud;
  cJSON *msg = cJSON_Parse(text);
  if (!msg) return;
  const cJSON *type = cJSON_GetObjectItemCaseSensitive(msg, "type");
  if (opt.verbose) logmsg("<- %s", text);
  if (cJSON_IsString(type) && strcmp(type->valuestring, "challenge") == 0) {
    const cJSON *nonce = cJSON_GetObjectItemCaseSensitive(msg, "nonce");
    char sig[131];
    hp_ident_sign_hello(&ident, cJSON_IsString(nonce) ? nonce->valuestring : "", sig);
    cJSON *h = cJSON_CreateObject();
    cJSON_AddStringToObject(h, "type", "hello");
    cJSON_AddStringToObject(h, "kind", "phone");
    cJSON_AddStringToObject(h, "name", opt.name);
    cJSON_AddStringToObject(h, "address", ident.address);
    cJSON_AddStringToObject(h, "crypto", "ed25519");
    cJSON_AddStringToObject(h, "signature", sig);
    cJSON_AddBoolToObject(h, "mock", mock_hook);
    cJSON_AddStringToObject(h, "program", "c " VERSION);
    cJSON *media = cJSON_AddArrayToObject(h, "media");
    cJSON_AddItemToArray(media, cJSON_CreateString("p2p"));
    if (opt.household && *opt.household) cJSON_AddStringToObject(h, "household", opt.household);
    p_send(NULL, h);
  } else if (cJSON_IsString(type) && strcmp(type->valuestring, "error") == 0 && !authed) {
    const cJSON *m = cJSON_GetObjectItemCaseSensitive(msg, "message");
    logmsg("server refused this phone: %s", cJSON_IsString(m) ? m->valuestring : "?");
  } else {
    if (cJSON_IsString(type) && strcmp(type->valuestring, "welcome") == 0) {
      authed = 1;
      logmsg("connected to %s as %s", opt.server, ident.address);
    }
    hp_phone_message(&phone, msg, now_ms());
  }
  cJSON_Delete(msg);
}

static void on_signal(int s) {
  (void)s;
  quit = 1;
}

static void handle_event(hp_event *ev) {
  switch (ev->type) {
    case EV_HOOK: hp_phone_hook(&phone, ev->a, now_ms()); break;
    case EV_DIGIT: hp_phone_digit(&phone, ev->a); break;
    case EV_LOCAL_SDP: hp_phone_local_sdp(&phone, ev->s1, ev->s2); break;
    case EV_MEDIA_FAILED: hp_phone_media_failed(&phone); break;
    case EV_MEDIA_CONNECTED: logmsg("IN CALL: audio connected"); break;
  }
  free(ev->s1);
  free(ev->s2);
}

static void usage(void) {
  fprintf(stderr,
          "usage: homephone-c [--mock [all|hook,audio,ringer]] [--server URL] [--name NAME]\n"
          "                   [--household ID] [--call ID] [--auto-answer S] [--hangup-after S]\n"
          "                   [--identity] [-v]\n"
          "Settings also come from HOMEPHONE_* environment variables (see .env.example).\n");
}

int main(int argc, char **argv) {
  char keyfile[512];
  snprintf(keyfile, sizeof keyfile, "%s/.config/homephone/device-key-c.json", env("HOME", "."));
  opt.server = env("HOMEPHONE_SERVER", "ws://localhost:8080/ws");
  opt.name = env("HOMEPHONE_PHONE_NAME", "Pi phone (C)");
  opt.household = env("HOMEPHONE_HOUSEHOLD", "");
  opt.call = env("HOMEPHONE_DEFAULT_CALL", "laptop");
  opt.mock = env("HOMEPHONE_MOCK", "");
  opt.handset = env("HOMEPHONE_HANDSET_DEVICE", "USB Audio");
  opt.ringer = env("HOMEPHONE_RINGER", "line");
  opt.chip = env("HOMEPHONE_GPIOCHIP", "/dev/gpiochip0");
  opt.stun = env("HOMEPHONE_STUN", "stun:stun.l.google.com:19302");
  opt.keyfile = env("HOMEPHONE_C_KEYFILE", keyfile);
  opt.hook_pin = atoi(env("HOMEPHONE_HOOK_PIN", "17"));
  opt.rm_pin = atoi(env("HOMEPHONE_RM_PIN", "27"));
  opt.fr_pin = atoi(env("HOMEPHONE_FR_PIN", "22"));
  opt.off_hook_high = strcmp(env("HOMEPHONE_OFF_HOOK_WHEN", "open"), "closed") != 0;

  static struct option longopts[] = {
      {"mock", optional_argument, 0, 'm'},   {"server", required_argument, 0, 's'},
      {"name", required_argument, 0, 'n'},   {"household", required_argument, 0, 'H'},
      {"call", required_argument, 0, 'c'},   {"auto-answer", required_argument, 0, 'a'},
      {"hangup-after", required_argument, 0, 'x'}, {"identity", no_argument, 0, 'i'},
      {"verbose", no_argument, 0, 'v'},      {"help", no_argument, 0, 'h'},
      {0, 0, 0, 0}};
  int ch;
  while ((ch = getopt_long(argc, argv, "vh", longopts, NULL)) != -1) {
    switch (ch) {
      case 'm': opt.mock = optarg ? optarg : "all"; break;
      case 's': opt.server = optarg; break;
      case 'n': opt.name = optarg; break;
      case 'H': opt.household = optarg; break;
      case 'c': opt.call = optarg; break;
      case 'a': opt.auto_answer = atof(optarg); break;
      case 'x': opt.hangup_after = atof(optarg); break;
      case 'i': opt.show_identity = 1; break;
      case 'v': opt.verbose = 1; break;
      default: usage(); return 2;
    }
  }
  setvbuf(stderr, NULL, _IOLBF, 0);

  if (load_or_create_key(opt.keyfile) != 0) return 1;
  if (opt.show_identity) {
    printf("Device account (ed25519) in %s\n  Polkadot address : %s\n", opt.keyfile, ident.address);
    printf("Add it to a household on the laptop:\n  homephone-server enroll --household home --address %s --name \"%s\"\n",
           ident.address, opt.name);
    return 0;
  }
  logmsg("homephone-c %s, device account %s", VERSION, ident.address);

  mock_hook = mocked("hook");
  if (events_init() != 0) return 1;
  line_config lc = {opt.chip, opt.hook_pin, opt.rm_pin, opt.fr_pin, opt.off_hook_high, mock_hook,
                    mocked("ringer") || strcmp(opt.ringer, "mock") == 0};
  if (line_start(&lc) != 0) return 1;
  if (audio_start(opt.handset, mocked("audio")) != 0) return 1;
  if (media_init(opt.stun) != 0) return 1;

  hp_ports ports = {p_send, p_tone, p_ringer, p_media_start, p_media_remote, p_media_stop,
                    p_level, p_mock_hook, p_log, NULL};
  hp_phone_init(&phone, &ports, opt.call, 1500);

  signal(SIGINT, on_signal);
  signal(SIGTERM, on_signal);
  signal(SIGPIPE, SIG_IGN);

  int stdin_ok = mock_hook && isatty(0);
  if (stdin_ok) printf("Mock phone: press Enter to lift / hang up the handset.\n");
  uint32_t backoff = 1000, retry_at = 0, last_status = 0, connected_at = 0;
  while (!quit) {
    uint32_t t = now_ms();
    if (ws.fd < 0 && (int32_t)(t - retry_at) >= 0) {
      authed = 0;
      if (ws_connect(&ws, opt.server, 5000) == 0) {
        backoff = 1000;
        connected_at = t;
      } else {
        logmsg("server %s unreachable; retrying in %us", opt.server, backoff / 1000);
        retry_at = t + backoff;
        backoff = backoff * 2 > 30000 ? 30000 : backoff * 2;
      }
    }
    struct pollfd fds[3] = {{events_fd(), POLLIN, 0}, {ws.fd, POLLIN, 0}, {stdin_ok ? 0 : -1, POLLIN, 0}};
    poll(fds, 3, 20);
    if (fds[0].revents & POLLIN) {
      hp_event ev;
      while (events_take(&ev)) handle_event(&ev);
    }
    if (ws.fd >= 0 && (fds[1].revents & (POLLIN | POLLHUP | POLLERR))) {
      if (ws_read(&ws, on_text, NULL) != 0) {
        logmsg("lost the server");
        ws_close(&ws);
        hp_phone_disconnected(&phone);
        retry_at = now_ms() + 1000;
      }
    }
    if (fds[2].revents & POLLIN) {
      char buf[256];
      if (read(0, buf, sizeof buf) <= 0) stdin_ok = 0;
      else line_mock_hook(!phone.off_hook);
    }
    t = now_ms();
    if (ws.fd >= 0 && !authed && t - connected_at > 10000) {
      logmsg("no welcome from the server within 10 s; reconnecting");
      ws_close(&ws);
      retry_at = t;
    }
    hp_phone_tick(&phone, t);
    if (lift_at && (int32_t)(t - lift_at) >= 0) {
      lift_at = 0;
      if (phone.state == HP_RINGING) {
        logmsg("(mock) lifting the handset");
        line_mock_hook(1);
      }
    }
    if (hangup_at && (int32_t)(t - hangup_at) >= 0) {
      hangup_at = 0;
      logmsg("(mock) hanging up");
      line_mock_hook(0);
    }
    /* Once a second during a call: lets the laptop page show what we hear. */
    if (authed && phone.state == HP_IN_CALL && t - last_status >= 1000) {
      last_status = t;
      hp_phone_report_status(&phone);
      if (opt.verbose || mocked("audio"))
        logmsg("earpiece level %.3f (peak %.3f)", (double)audio_level(), (double)audio_peak_level());
    }
  }
  logmsg("stopping");
  media_stop();
  audio_stop();
  line_stop();
  ws_close(&ws);
  return 0;
}
