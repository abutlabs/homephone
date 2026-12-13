#include "ws.h"

#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/select.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#ifdef ESP_PLATFORM
#include "esp_random.h"
static int fill_random(void *buf, size_t n) {
  esp_fill_random(buf, n);
  return (int)n;
}
#else
#include <sys/random.h>
static int fill_random(void *buf, size_t n) { return (int)getrandom(buf, n, 0); }
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

/* Not every libc has memmem. */
static char *find(char *hay, size_t n, const char *needle, size_t m) {
  for (size_t i = 0; i + m <= n; i++)
    if (memcmp(hay + i, needle, m) == 0) return hay + i;
  return NULL;
}

static char *frag;   /* a fragmented message being reassembled */
static size_t frag_len;

static int parse_url(const char *url, char *host, size_t hl, char *port, size_t pl, char *path, size_t ppl) {
  if (strncmp(url, "ws://", 5) != 0) return -1;
  const char *h = url + 5;
  const char *slash = strchr(h, '/');
  const char *end = slash ? slash : h + strlen(h);
  const char *colon = memchr(h, ':', (size_t)(end - h));
  size_t n = (size_t)((colon ? colon : end) - h);
  if (n == 0 || n >= hl) return -1;
  memcpy(host, h, n);
  host[n] = 0;
  if (colon) snprintf(port, pl, "%.*s", (int)(end - colon - 1), colon + 1);
  else snprintf(port, pl, "80");
  snprintf(path, ppl, "%s", slash ? slash : "/");
  return 0;
}

static void b64(const uint8_t *in, size_t n, char *out) {
  static const char t[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  size_t o = 0;
  for (size_t i = 0; i < n; i += 3) {
    uint32_t v = (uint32_t)in[i] << 16 | (i + 1 < n ? in[i + 1] << 8 : 0) | (i + 2 < n ? in[i + 2] : 0);
    out[o++] = t[v >> 18 & 63];
    out[o++] = t[v >> 12 & 63];
    out[o++] = i + 1 < n ? t[v >> 6 & 63] : '=';
    out[o++] = i + 2 < n ? t[v & 63] : '=';
  }
  out[o] = 0;
}

/* select(), not poll(): ESP-IDF's lwIP only has select. */
static int wait_fd(int fd, int for_write, int timeout_ms) {
  fd_set set;
  FD_ZERO(&set);
  FD_SET(fd, &set);
  struct timeval tv = {timeout_ms / 1000, (timeout_ms % 1000) * 1000};
  int r = for_write ? select(fd + 1, NULL, &set, NULL, &tv) : select(fd + 1, &set, NULL, NULL, &tv);
  return r == 1 ? 0 : -1;
}

static int write_all(int fd, const void *buf, size_t n) {
  const uint8_t *p = buf;
  while (n) {
    ssize_t w = send(fd, p, n, MSG_NOSIGNAL);
    if (w < 0) {
      if (errno == EINTR) continue;
      if (errno == EAGAIN && wait_fd(fd, 1, 5000) == 0) continue;
      return -1;
    }
    p += w;
    n -= (size_t)w;
  }
  return 0;
}

static void append(hp_ws *ws, const void *data, size_t n) {
  if (ws->len + n > ws->cap) {
    ws->cap = (ws->len + n) * 2 + 4096;
    ws->buf = realloc(ws->buf, ws->cap);
  }
  memcpy(ws->buf + ws->len, data, n);
  ws->len += n;
}

int ws_connect(hp_ws *ws, const char *url, int timeout_ms) {
  char host[256], port[16], path[512];
  memset(ws, 0, sizeof *ws);
  ws->fd = -1;
  if (parse_url(url, host, sizeof host, port, sizeof port, path, sizeof path) != 0) {
    fprintf(stderr, "only ws:// URLs are supported: %s\n", url);
    return -1;
  }
  struct addrinfo hints = {0}, *res = NULL;
  hints.ai_socktype = SOCK_STREAM;
  if (getaddrinfo(host, port, &hints, &res) != 0) return -1;
  int fd = -1;
  for (struct addrinfo *a = res; a; a = a->ai_next) {
    fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol);
    if (fd < 0) continue;
    fcntl(fd, F_SETFL, fcntl(fd, F_GETFL, 0) | O_NONBLOCK);
    if (connect(fd, a->ai_addr, a->ai_addrlen) == 0) break;
    if (errno == EINPROGRESS && wait_fd(fd, 1, timeout_ms) == 0) {
      int err = 0;
      socklen_t l = sizeof err;
      getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &l);
      if (err == 0) break;
    }
    close(fd);
    fd = -1;
  }
  freeaddrinfo(res);
  if (fd < 0) return -1;
  int one = 1;
  setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
  ws->fd = fd;

  uint8_t key[16];
  char key64[32];
  if (fill_random(key, sizeof key) != sizeof key) goto fail;
  b64(key, sizeof key, key64);
  char req[1024];
  int n = snprintf(req, sizeof req,
                   "GET %s HTTP/1.1\r\nHost: %s:%s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                   "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n",
                   path, host, port, key64);
  if (write_all(fd, req, (size_t)n) != 0) goto fail;

  /* Read the HTTP response headers. */
  for (;;) {
    if (wait_fd(fd, 0, timeout_ms) != 0) goto fail;
    char tmp[1024];
    ssize_t r = recv(fd, tmp, sizeof tmp, 0);
    if (r <= 0) goto fail;
    append(ws, tmp, (size_t)r);
    char *end = find(ws->buf, ws->len, "\r\n\r\n", 4);
    if (!end) {
      if (ws->len > 8192) goto fail;
      continue;
    }
    if (ws->len < 12 || memcmp(ws->buf + 8, " 101", 4) != 0) goto fail;
    size_t hdr = (size_t)(end + 4 - ws->buf);
    memmove(ws->buf, ws->buf + hdr, ws->len - hdr);
    ws->len -= hdr;
    return 0;
  }
fail:
  ws_close(ws);
  return -1;
}

static int send_frame(hp_ws *ws, int opcode, const uint8_t *data, size_t n) {
  uint8_t hdr[14];
  size_t h = 0;
  hdr[h++] = (uint8_t)(0x80 | opcode);
  if (n < 126) {
    hdr[h++] = (uint8_t)(0x80 | n);
  } else if (n < 65536) {
    hdr[h++] = 0x80 | 126;
    hdr[h++] = (uint8_t)(n >> 8);
    hdr[h++] = (uint8_t)n;
  } else {
    hdr[h++] = 0x80 | 127;
    for (int i = 7; i >= 0; i--) hdr[h++] = (uint8_t)((uint64_t)n >> (8 * i));
  }
  uint8_t mask[4];
  if (fill_random(mask, 4) != 4) return -1;
  memcpy(hdr + h, mask, 4);
  h += 4;
  uint8_t *out = malloc(h + n);
  if (!out) return -1;
  memcpy(out, hdr, h);
  for (size_t i = 0; i < n; i++) out[h + i] = data[i] ^ mask[i & 3];
  int rc = write_all(ws->fd, out, h + n);
  free(out);
  return rc;
}

int ws_send_text(hp_ws *ws, const char *text) {
  if (ws->fd < 0) return -1;
  return send_frame(ws, 1, (const uint8_t *)text, strlen(text));
}

int ws_read(hp_ws *ws, void (*on_text)(const char *, size_t, void *), void *ud) {
  char tmp[8192];
  for (;;) {
    ssize_t r = recv(ws->fd, tmp, sizeof tmp, MSG_DONTWAIT);
    if (r == 0) return -1;
    if (r < 0) {
      if (errno == EAGAIN || errno == EWOULDBLOCK) break;
      if (errno == EINTR) continue;
      return -1;
    }
    append(ws, tmp, (size_t)r);
  }
  /* Parse every complete frame. */
  for (;;) {
    if (ws->len < 2) return 0;
    uint8_t *b = (uint8_t *)ws->buf;
    int fin = b[0] & 0x80, op = b[0] & 0x0F, masked = b[1] & 0x80;
    uint64_t n = b[1] & 0x7F;
    size_t h = 2;
    if (n == 126) {
      if (ws->len < 4) return 0;
      n = (uint64_t)b[2] << 8 | b[3];
      h = 4;
    } else if (n == 127) {
      if (ws->len < 10) return 0;
      n = 0;
      for (int i = 0; i < 8; i++) n = n << 8 | b[2 + i];
      h = 10;
    }
    uint8_t mk[4] = {0};
    if (masked) {
      if (ws->len < h + 4) return 0;
      memcpy(mk, b + h, 4);
      h += 4;
    }
    if (n > (1u << 24)) return -1; /* 16 MB: something's wrong */
    if (ws->len < h + n) return 0;
    uint8_t *p = b + h;
    if (masked)
      for (uint64_t i = 0; i < n; i++) p[i] ^= mk[i & 3];

    if (op == 8) return -1; /* close */
    if (op == 9) send_frame(ws, 10, p, (size_t)n); /* ping -> pong */
    if (op == 1 || op == 0) {
      frag = realloc(frag, frag_len + n + 1);
      memcpy(frag + frag_len, p, n);
      frag_len += n;
      frag[frag_len] = 0;
      if (fin) {
        on_text(frag, frag_len, ud);
        frag_len = 0;
      }
    }
    size_t used = h + (size_t)n;
    memmove(ws->buf, ws->buf + used, ws->len - used);
    ws->len -= used;
  }
}

void ws_close(hp_ws *ws) {
  if (ws->fd >= 0) {
    send_frame(ws, 8, NULL, 0);
    close(ws->fd);
  }
  ws->fd = -1;
  free(ws->buf);
  ws->buf = NULL;
  ws->len = ws->cap = 0;
  frag_len = 0;
}
