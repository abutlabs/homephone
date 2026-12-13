/* The phone's own Polkadot account, ed25519 flavour.
 *
 * The Python phone uses an sr25519 account. sr25519 has no small C library,
 * so the C phone uses ed25519, which Polkadot also supports: the SS58 address
 * is a normal Polkadot account. It signs the ringing server's challenge
 * ("homephone-hello:<nonce>"), and the hello says crypto = "ed25519".
 *
 * The secret is a 32-byte seed. Storing it is up to the platform. */
#ifndef HP_IDENT_H
#define HP_IDENT_H

#include <stdint.h>

#define HP_ADDRESS_MAX 64

typedef struct {
  uint8_t seed[32];
  uint8_t secret[64]; /* monocypher's expanded secret key */
  uint8_t public_key[32];
  char address[HP_ADDRESS_MAX]; /* SS58, Polkadot prefix 0 */
} hp_ident;

void hp_ident_from_seed(hp_ident *id, const uint8_t seed[32]);
/* "0x" + 128 hex digits + NUL */
void hp_ident_sign_hello(const hp_ident *id, const char *nonce, char out[131]);
/* SS58 encode a 32-byte public key with a one-byte network prefix (0..63). */
void hp_ss58_encode(const uint8_t pub[32], uint8_t prefix, char out[HP_ADDRESS_MAX]);
void hp_hex(const uint8_t *in, int n, char *out); /* out: 2n+1 chars */
int hp_unhex(const char *in, uint8_t *out, int n); /* 0 on success */

#endif
