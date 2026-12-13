/* A small WebSocket client (RFC 6455), text frames only, ws:// only.
 * Enough for the ringing server. On the ESP32, ESP-IDF's esp_websocket_client
 * takes its place. */
#ifndef HP_WS_H
#define HP_WS_H

#include <stddef.h>

typedef struct {
  int fd;
  char *buf; /* received bytes not yet parsed */
  size_t len, cap;
} hp_ws;

/* Connect and do the HTTP upgrade. 0 on success. */
int ws_connect(hp_ws *ws, const char *url, int timeout_ms);
int ws_send_text(hp_ws *ws, const char *text);
/* Read what's available (call when fd is readable). Returns -1 when the
 * connection closed, else 0. Complete text messages go to on_text. */
int ws_read(hp_ws *ws, void (*on_text)(const char *text, size_t n, void *ud), void *ud);
void ws_close(hp_ws *ws);

#endif
