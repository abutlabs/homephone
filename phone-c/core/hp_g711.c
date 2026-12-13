#include "hp_g711.h"

#include <math.h>

/* ITU-T G.711 A-law, the classic Sun reference algorithm. */
static const int16_t seg_end[8] = {0x1F, 0x3F, 0x7F, 0xFF, 0x1FF, 0x3FF, 0x7FF, 0xFFF};

uint8_t hp_alaw_encode(int16_t pcm) {
  int v = pcm >> 3; /* 13-bit magnitude */
  uint8_t mask;
  if (v >= 0) {
    mask = 0xD5;
  } else {
    mask = 0x55;
    v = -v - 1;
  }
  int seg = 0;
  while (seg < 8 && v > seg_end[seg]) seg++;
  if (seg >= 8) return (uint8_t)(0x7F ^ mask);
  uint8_t aval = (uint8_t)(seg << 4);
  aval |= (seg < 2) ? ((v >> 1) & 0x0F) : ((v >> seg) & 0x0F);
  return (uint8_t)(aval ^ mask);
}

int16_t hp_alaw_decode(uint8_t a) {
  a ^= 0x55;
  int t = (a & 0x0F) << 4;
  int seg = (a & 0x70) >> 4;
  switch (seg) {
    case 0:
      t += 8;
      break;
    case 1:
      t += 0x108;
      break;
    default:
      t += 0x108;
      t <<= seg - 1;
  }
  return (int16_t)((a & 0x80) ? t : -t);
}

void hp_alaw_encode_buf(const int16_t *pcm, uint8_t *out, size_t n) {
  for (size_t i = 0; i < n; i++) out[i] = hp_alaw_encode(pcm[i]);
}

void hp_alaw_decode_buf(const uint8_t *in, int16_t *pcm, size_t n) {
  for (size_t i = 0; i < n; i++) pcm[i] = hp_alaw_decode(in[i]);
}

float hp_rms(const int16_t *pcm, size_t n) {
  if (n == 0) return 0.0f;
  double sum = 0;
  for (size_t i = 0; i < n; i++) {
    double s = pcm[i] / 32768.0;
    sum += s * s;
  }
  return (float)sqrt(sum / (double)n);
}
