/* The phone on an ESP32-S3: Wi-Fi, then the same phone core and main loop
 * as the Raspberry Pi build (linux/main.c), with ESP-IDF underneath.
 *
 * Settings come from menuconfig (idf.py menuconfig -> Homephone). The device
 * key (an ed25519 seed) is created on first boot and kept in NVS flash. */
#include <stdio.h>
#include <string.h>
#include <sys/select.h>

#include "audio.h"
#include "cJSON.h"
#include "esp_event.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "events.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "hp_ident.h"
#include "hp_phone.h"
#include "line.h"
#include "media.h"
#include "nvs_flash.h"
#include "sdkconfig.h"
#include "ws.h"

#define VERSION "0.1.0"
static const char *TAG = "homephone";

static hp_ws ws = {.fd = -1};
static hp_phone phone;
static hp_ident ident;
static int authed;
static EventGroupHandle_t wifi_events;

static uint32_t now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

/* ---- device key in NVS ---------------------------------------------------- */

static void load_or_create_key(void) {
  uint8_t seed[32];
  size_t len = sizeof seed;
  nvs_handle_t h;
  ESP_ERROR_CHECK(nvs_open("homephone", NVS_READWRITE, &h));
  if (nvs_get_blob(h, "seed", seed, &len) != ESP_OK || len != 32) {
    esp_fill_random(seed, 32); /* hardware RNG; Wi-Fi/BT on, so it's true random */
    ESP_ERROR_CHECK(nvs_set_blob(h, "seed", seed, 32));
    ESP_ERROR_CHECK(nvs_commit(h));
    ESP_LOGI(TAG, "created the device account");
  }
  nvs_close(h);
  hp_ident_from_seed(&ident, seed);
}

/* ---- Wi-Fi ---------------------------------------------------------------- */

static void on_wifi(void *arg, esp_event_base_t base, int32_t id, void *data) {
  (void)arg;
  (void)data;
  if (base == WIFI_EVENT && (id == WIFI_EVENT_STA_START || id == WIFI_EVENT_STA_DISCONNECTED)) {
    xEventGroupClearBits(wifi_events, 1);
    esp_wifi_connect();
  } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    xEventGroupSetBits(wifi_events, 1);
  }
}

static void wifi_start(void) {
  wifi_events = xEventGroupCreate();
  ESP_ERROR_CHECK(esp_netif_init());
  ESP_ERROR_CHECK(esp_event_loop_create_default());
  esp_netif_create_default_wifi_sta();
  wifi_init_config_t init = WIFI_INIT_CONFIG_DEFAULT();
  ESP_ERROR_CHECK(esp_wifi_init(&init));
  esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, on_wifi, NULL);
  esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, on_wifi, NULL);
  wifi_config_t cfg = {0};
  snprintf((char *)cfg.sta.ssid, sizeof cfg.sta.ssid, "%s", CONFIG_HP_WIFI_SSID);
  snprintf((char *)cfg.sta.password, sizeof cfg.sta.password, "%s", CONFIG_HP_WIFI_PASSWORD);
  ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
  ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &cfg));
  /* Lowest latency for call audio: no Wi-Fi power saving. */
  esp_wifi_set_ps(WIFI_PS_NONE);
  ESP_ERROR_CHECK(esp_wifi_start());
}

/* ---- ports: what the phone core can do ------------------------------------ */

static void p_send(void *ctx, cJSON *msg) {
  (void)ctx;
  char *text = cJSON_PrintUnformatted(msg);
  cJSON_Delete(msg);
  if (ws.fd >= 0) ws_send_text(&ws, text);
  cJSON_free(text);
}
static void p_tone(void *ctx, hp_tone t) { (void)ctx; audio_tone(t); }
static void p_ringer(void *ctx, int on) { (void)ctx; line_ring(on); }
static void p_media_start(void *ctx, int offerer) { (void)ctx; media_start(offerer); }
static void p_media_remote(void *ctx, const char *k, const char *s) { (void)ctx; media_remote(k, s); }
static void p_media_stop(void *ctx) { (void)ctx; media_stop(); }
static float p_level(void *ctx) { (void)ctx; return audio_level(); }
static void p_log(void *ctx, const char *m) { (void)ctx; ESP_LOGI(TAG, "%s", m); }

static void on_text(const char *text, size_t n, void *ud) {
  (void)n;
  (void)ud;
  cJSON *msg = cJSON_Parse(text);
  if (!msg) return;
  const cJSON *type = cJSON_GetObjectItemCaseSensitive(msg, "type");
  if (cJSON_IsString(type) && strcmp(type->valuestring, "challenge") == 0) {
    const cJSON *nonce = cJSON_GetObjectItemCaseSensitive(msg, "nonce");
    char sig[131];
    hp_ident_sign_hello(&ident, cJSON_IsString(nonce) ? nonce->valuestring : "", sig);
    cJSON *h = cJSON_CreateObject();
    cJSON_AddStringToObject(h, "type", "hello");
    cJSON_AddStringToObject(h, "kind", "phone");
    cJSON_AddStringToObject(h, "name", CONFIG_HP_PHONE_NAME);
    cJSON_AddStringToObject(h, "address", ident.address);
    cJSON_AddStringToObject(h, "crypto", "ed25519");
    cJSON_AddStringToObject(h, "signature", sig);
    cJSON_AddStringToObject(h, "program", "esp32 " VERSION);
    cJSON *media = cJSON_AddArrayToObject(h, "media");
    cJSON_AddItemToArray(media, cJSON_CreateString("p2p"));
    if (CONFIG_HP_HOUSEHOLD[0]) cJSON_AddStringToObject(h, "household", CONFIG_HP_HOUSEHOLD);
    p_send(NULL, h);
  } else {
    if (cJSON_IsString(type) && strcmp(type->valuestring, "welcome") == 0) {
      authed = 1;
      ESP_LOGI(TAG, "connected to %s as %s", CONFIG_HP_SERVER, ident.address);
    }
    hp_phone_message(&phone, msg, now_ms());
  }
  cJSON_Delete(msg);
}

static void handle_event(hp_event *ev) {
  switch (ev->type) {
    case EV_HOOK: hp_phone_hook(&phone, ev->a, now_ms()); break;
    case EV_DIGIT: hp_phone_digit(&phone, ev->a); break;
    case EV_LOCAL_SDP: hp_phone_local_sdp(&phone, ev->s1, ev->s2); break;
    case EV_MEDIA_FAILED: hp_phone_media_failed(&phone); break;
    case EV_MEDIA_CONNECTED: ESP_LOGI(TAG, "IN CALL: audio connected"); break;
  }
  free(ev->s1);
  free(ev->s2);
}

static void report_memory(const char *when) {
  ESP_LOGI(TAG, "memory %s: internal free %u (lowest %u), PSRAM free %u", when,
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL),
           (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}

#ifdef CONFIG_HP_SELFTEST
int hp_test_core_main(void);
#endif

void app_main(void) {
  ESP_LOGI(TAG, "homephone %s on ESP32-S3", VERSION);
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    nvs_flash_init();
  }
#ifdef CONFIG_HP_SELFTEST
  /* Runs the same unit tests as the Linux build (tests/test_core.c), on the
   * ESP32-S3 itself or under QEMU, then stops. */
  int rc = hp_test_core_main();
  printf("HP_SELFTEST %s\n", rc == 0 ? "PASSED" : "FAILED");
  report_memory("after self-test");
  return;
#endif
  load_or_create_key();
  ESP_LOGI(TAG, "device account %s", ident.address);
  report_memory("at start");

  events_init();
  line_config lc = {NULL, CONFIG_HP_PIN_SHK, CONFIG_HP_PIN_RM, CONFIG_HP_PIN_FR, 1, 0, 0};
  if (line_start(&lc) != 0) ESP_LOGE(TAG, "line board GPIO setup failed");
  if (audio_start(NULL, 0) != 0) ESP_LOGE(TAG, "codec setup failed; check the wiring to the audio module");
  wifi_start();
  media_init(CONFIG_HP_STUN);

  hp_ports ports = {p_send, p_tone, p_ringer, p_media_start, p_media_remote, p_media_stop,
                    p_level, NULL, p_log, NULL};
  hp_phone_init(&phone, &ports, CONFIG_HP_DEFAULT_CALL, 1500);

  uint32_t backoff = 1000, retry_at = 0, last_status = 0, connected_at = 0, last_mem = 0;
  for (;;) {
    uint32_t t = now_ms();
    if (ws.fd < 0 && (int32_t)(t - retry_at) >= 0 && (xEventGroupGetBits(wifi_events) & 1)) {
      authed = 0;
      if (ws_connect(&ws, CONFIG_HP_SERVER, 5000) == 0) {
        backoff = 1000;
        connected_at = t;
      } else {
        ESP_LOGW(TAG, "server %s unreachable; retrying in %us", CONFIG_HP_SERVER, (unsigned)(backoff / 1000));
        retry_at = t + backoff;
        backoff = backoff * 2 > 30000 ? 30000 : backoff * 2;
      }
    }
    if (ws.fd >= 0) {
      fd_set rd;
      FD_ZERO(&rd);
      FD_SET(ws.fd, &rd);
      struct timeval tv = {0, 20000};
      if (select(ws.fd + 1, &rd, NULL, NULL, &tv) > 0 && ws_read(&ws, on_text, NULL) != 0) {
        ESP_LOGW(TAG, "lost the server");
        ws_close(&ws);
        hp_phone_disconnected(&phone);
        retry_at = now_ms() + 1000;
      }
    } else {
      vTaskDelay(pdMS_TO_TICKS(20));
    }
    hp_event ev;
    while (events_take(&ev)) handle_event(&ev);
    t = now_ms();
    if (ws.fd >= 0 && !authed && t - connected_at > 10000) {
      ESP_LOGW(TAG, "no welcome from the server within 10 s; reconnecting");
      ws_close(&ws);
      retry_at = t;
    }
    hp_phone_tick(&phone, t);
    if (authed && phone.state == HP_IN_CALL && t - last_status >= 1000) {
      last_status = t;
      hp_phone_report_status(&phone);
    }
    if (t - last_mem >= 10000) {
      last_mem = t;
      report_memory(hp_state_name(phone.state));
    }
  }
}
