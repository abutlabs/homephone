#include "line.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/gpio.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#include "events.h"
#include "hp_line.h"

static line_config cfg;
static pthread_t thread;
static atomic_int running, want_ring, ringing_now;
static int hook_fd = -1, out_fd = -1;

static uint32_t now_ms(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

static int request(const char *consumer, const unsigned *pins, int n, uint64_t flags, uint64_t values) {
  int chip = open(cfg.chip, O_RDWR | O_CLOEXEC);
  if (chip < 0) {
    fprintf(stderr, "gpio: can't open %s: %s\n", cfg.chip, strerror(errno));
    return -1;
  }
  struct gpio_v2_line_request req;
  memset(&req, 0, sizeof req);
  for (int i = 0; i < n; i++) req.offsets[i] = pins[i];
  req.num_lines = (unsigned)n;
  snprintf(req.consumer, sizeof req.consumer, "%s", consumer);
  req.config.flags = flags;
  if (flags & GPIO_V2_LINE_FLAG_OUTPUT) {
    req.config.num_attrs = 1;
    req.config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
    req.config.attrs[0].attr.values = values;
    req.config.attrs[0].mask = (1u << n) - 1;
  }
  int rc = ioctl(chip, GPIO_V2_GET_LINE_IOCTL, &req);
  close(chip);
  if (rc < 0) {
    fprintf(stderr, "gpio: can't claim pins on %s: %s (is another program using them?)\n", cfg.chip,
            strerror(errno));
    return -1;
  }
  return req.fd;
}

static int read_hook(void) {
  struct gpio_v2_line_values v = {.bits = 0, .mask = 1};
  if (ioctl(hook_fd, GPIO_V2_LINE_GET_VALUES_IOCTL, &v) < 0) return 0;
  int high = (int)(v.bits & 1);
  return cfg.off_hook_high ? high : !high;
}

static void write_ring(int rm, int fr) {
  /* line 0 = RM, line 1 = F/R */
  struct gpio_v2_line_values v = {.bits = (uint64_t)(rm ? 1 : 0) | (uint64_t)(fr ? 2 : 0), .mask = 3};
  ioctl(out_fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &v);
}

static void *loop(void *arg) {
  (void)arg;
  hp_hook_dec dec;
  hp_ring ring;
  hp_ring_init(&ring);
  uint32_t t = now_ms();
  int lifted = hook_fd >= 0 ? read_hook() : 0;
  hp_hook_init(&dec, lifted, t);
  if (lifted) events_post(EV_HOOK, 1, NULL, NULL);
  int last_rm = -1, last_fr = -1;
  while (running) {
    t = now_ms();
    if (hook_fd >= 0) {
      int digit = 0;
      int level = read_hook();
      switch (hp_hook_feed(&dec, level, t, &digit)) {
        case HP_HOOK_LIFTED: events_post(EV_HOOK, 1, NULL, NULL); break;
        case HP_HOOK_HUNG_UP: events_post(EV_HOOK, 0, NULL, NULL); break;
        case HP_HOOK_DIGIT: events_post(EV_DIGIT, digit, NULL, NULL); break;
        default: break;
      }
      /* Ring trip: stop the bell the moment the handset is lifted, without
       * waiting for the main loop (datasheet: within 500 ms). */
      if (dec.stable && ring.ringing) want_ring = 0;
    }
    if (want_ring && !ring.ringing) hp_ring_start(&ring, t);
    if (!want_ring && ring.ringing) hp_ring_stop(&ring, t);
    hp_ring_step(&ring, t);
    ringing_now = ring.ringing;
    if (out_fd >= 0 && (ring.rm != last_rm || ring.fr != last_fr)) {
      write_ring(ring.rm, ring.fr);
      last_rm = ring.rm;
      last_fr = ring.fr;
    }
    usleep(2000);
  }
  if (out_fd >= 0) write_ring(0, 1);
  return NULL;
}

int line_start(const line_config *c) {
  cfg = *c;
  if (!cfg.hook_mock) {
    unsigned pin = (unsigned)cfg.hook_pin;
    /* Pull-up, like the Python phone: harmless with the AG1171 (which drives
     * SHK), and what a plain switch to ground needs. */
    hook_fd = request("homephone-hook", &pin, 1, GPIO_V2_LINE_FLAG_INPUT | GPIO_V2_LINE_FLAG_BIAS_PULL_UP, 0);
    if (hook_fd < 0) return -1;
  }
  if (!cfg.ringer_mock) {
    unsigned pins[2] = {(unsigned)cfg.rm_pin, (unsigned)cfg.fr_pin};
    out_fd = request("homephone-ring", pins, 2, GPIO_V2_LINE_FLAG_OUTPUT, 2 /* RM low, F/R high */);
    if (out_fd < 0) return -1;
  }
  running = 1;
  return pthread_create(&thread, NULL, loop, NULL);
}

void line_stop(void) {
  if (!running) return;
  running = 0;
  pthread_join(thread, NULL);
  if (hook_fd >= 0) close(hook_fd);
  if (out_fd >= 0) close(out_fd);
  hook_fd = out_fd = -1;
}

void line_ring(int on) {
  if (on && !want_ring) fprintf(stderr, cfg.ringer_mock ? "[mock ringer] brrring brrring\n" : "ringing the bell\n");
  want_ring = on;
}

int line_ringing(void) { return want_ring; }

void line_mock_hook(int off_hook) { events_post(EV_HOOK, off_hook, NULL, NULL); }
