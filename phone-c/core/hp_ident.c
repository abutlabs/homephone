#include "hp_ident.h"

#include <string.h>

#include "monocypher-ed25519.h"
#include "monocypher.h"

static const char HELLO_PREFIX[] = "homephone-hello:";

void hp_hex(const uint8_t *in, int n, char *out) {
  static const char d[] = "0123456789abcdef";
  for (int i = 0; i < n; i++) {
    out[2 * i] = d[in[i] >> 4];
    out[2 * i + 1] = d[in[i] & 15];
  }
  out[2 * n] = 0;
}

static int nib(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

int hp_unhex(const char *in, uint8_t *out, int n) {
  if (in[0] == '0' && in[1] == 'x') in += 2;
  if ((int)strlen(in) != 2 * n) return -1;
  for (int i = 0; i < n; i++) {
    int hi = nib(in[2 * i]), lo = nib(in[2 * i + 1]);
    if (hi < 0 || lo < 0) return -1;
    out[i] = (uint8_t)(hi << 4 | lo);
  }
  return 0;
}

void hp_ss58_encode(const uint8_t pub[32], uint8_t prefix, char out[HP_ADDRESS_MAX]) {
  /* payload = prefix || pubkey || blake2b-512("SS58PRE" || prefix || pubkey)[0..2] */
  uint8_t buf[7 + 33];
  uint8_t payload[35];
  uint8_t hash[64];
  memcpy(buf, "SS58PRE", 7);
  buf[7] = prefix;
  memcpy(buf + 8, pub, 32);
  crypto_blake2b(hash, 64, buf, sizeof buf);
  payload[0] = prefix;
  memcpy(payload + 1, pub, 32);
  payload[33] = hash[0];
  payload[34] = hash[1];

  /* base58 (Bitcoin alphabet) */
  static const char alpha[] = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz";
  uint8_t digits[64] = {0};
  int len = 0;
  for (int i = 0; i < 35; i++) {
    int carry = payload[i];
    for (int j = 0; j < len; j++) {
      carry += digits[j] << 8;
      digits[j] = (uint8_t)(carry % 58);
      carry /= 58;
    }
    while (carry) {
      digits[len++] = (uint8_t)(carry % 58);
      carry /= 58;
    }
  }
  int o = 0;
  for (int i = 0; i < 35 && payload[i] == 0; i++) out[o++] = '1';
  for (int i = len - 1; i >= 0; i--) out[o++] = alpha[digits[i]];
  out[o] = 0;
}

void hp_ident_from_seed(hp_ident *id, const uint8_t seed[32]) {
  uint8_t s[32];
  memcpy(id->seed, seed, 32);
  memcpy(s, seed, 32); /* key_pair wipes its seed argument */
  crypto_ed25519_key_pair(id->secret, id->public_key, s);
  hp_ss58_encode(id->public_key, 0, id->address);
}

void hp_ident_sign_hello(const hp_ident *id, const char *nonce, char out[131]) {
  uint8_t msg[sizeof HELLO_PREFIX + 128];
  size_t pl = sizeof HELLO_PREFIX - 1, nl = strlen(nonce);
  if (nl > 128) nl = 128;
  memcpy(msg, HELLO_PREFIX, pl);
  memcpy(msg + pl, nonce, nl);
  uint8_t sig[64];
  crypto_ed25519_sign(sig, id->secret, msg, pl + nl);
  out[0] = '0';
  out[1] = 'x';
  hp_hex(sig, 64, out + 2);
}
