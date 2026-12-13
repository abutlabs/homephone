/* The AG1171 line board on the ESP32's GPIO pins: the same logic as the Pi
 * (core/hp_line.c), run from a 2 ms esp_timer. */
#include <stdatomic.h>
#include <stdio.h>

#include "driver/gpio.h"
#include "esp_timer.h"
#include "events.h"
#include "hp_line.h"
#include "line.h"

static line_config cfg;
static esp_timer_handle_t timer;
static hp_hook_dec dec;
static hp_ring ring;
static atomic_int want_ring;

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

static int read_hook(void) {
  int high = gpio_get_level(cfg.hook_pin);
  return cfg.off_hook_high ? high : !high;
}

static void tick(void *arg) {
  (void)arg;
  uint32_t t = now_ms();
  if (!cfg.hook_mock) {
    int digit = 0;
    switch (hp_hook_feed(&dec, read_hook(), t, &digit)) {
      case HP_HOOK_LIFTED: events_post(EV_HOOK, 1, NULL, NULL); break;
      case HP_HOOK_HUNG_UP: events_post(EV_HOOK, 0, NULL, NULL); break;
      case HP_HOOK_DIGIT: events_post(EV_DIGIT, digit, NULL, NULL); break;
      default: break;
    }
    if (dec.stable && ring.ringing) want_ring = 0; /* ring trip */
  }
  if (want_ring && !ring.ringing) hp_ring_start(&ring, t);
  if (!want_ring && ring.ringing) hp_ring_stop(&ring, t);
  hp_ring_step(&ring, t);
  if (!cfg.ringer_mock) {
    gpio_set_level(cfg.rm_pin, ring.rm);
    gpio_set_level(cfg.fr_pin, ring.fr);
  }
}

int line_start(const line_config *c) {
  cfg = *c;
  hp_ring_init(&ring);
  if (!cfg.ringer_mock) {
    gpio_config_t out = {.pin_bit_mask = (1ULL << cfg.rm_pin) | (1ULL << cfg.fr_pin), .mode = GPIO_MODE_OUTPUT};
    gpio_config(&out);
    gpio_set_level(cfg.rm_pin, 0);
    gpio_set_level(cfg.fr_pin, 1);
  }
  if (!cfg.hook_mock) {
    gpio_config_t in = {.pin_bit_mask = 1ULL << cfg.hook_pin, .mode = GPIO_MODE_INPUT,
                        .pull_up_en = GPIO_PULLUP_ENABLE};
    gpio_config(&in);
    hp_hook_init(&dec, read_hook(), now_ms());
    if (dec.off_hook) events_post(EV_HOOK, 1, NULL, NULL);
  }
  esp_timer_create_args_t args = {.callback = tick, .name = "line"};
  if (esp_timer_create(&args, &timer) != ESP_OK) return -1;
  return esp_timer_start_periodic(timer, 2000) == ESP_OK ? 0 : -1;
}

void line_stop(void) {
  esp_timer_stop(timer);
  if (!cfg.ringer_mock) {
    gpio_set_level(cfg.rm_pin, 0);
    gpio_set_level(cfg.fr_pin, 1);
  }
}

void line_ring(int on) {
  if (on && !want_ring) printf(cfg.ringer_mock ? "[mock ringer] brrring brrring\n" : "ringing the bell\n");
  want_ring = on;
}

int line_ringing(void) { return want_ring; }

void line_mock_hook(int off_hook) { events_post(EV_HOOK, off_hook, NULL, NULL); }
