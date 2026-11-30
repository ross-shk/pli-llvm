/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* rt_crypto.c — SHA-256 digest + UUID4 runtime helpers.
 *
 * SHA-256 core is a self-contained public-domain implementation (FIPS 180-4),
 * internal symbols prefixed with `pli_sha256_` to avoid collisions. UUID4 uses
 * a small xorshift PRNG seeded from the platform time seam so the portable TU
 * stays branch-free (no pthread/Win32 directly). */
#include "pli_rt.h"

/* ---------------- SHA-256 (public domain, FIPS 180-4) ---------------- */

static const uint32_t pli_sha256_k[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1,
    0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786,
    0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
    0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b,
    0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a,
    0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

static uint32_t pli_sha256_rotr(uint32_t x, unsigned n) {
  return (x >> n) | (x << (32 - n));
}

static void pli_sha256_compress(uint32_t h[8], const uint8_t block[64]) {
  uint32_t w[64];
  for (int i = 0; i < 16; ++i)
    w[i] = ((uint32_t)block[i * 4] << 24) | ((uint32_t)block[i * 4 + 1] << 16) |
           ((uint32_t)block[i * 4 + 2] << 8) | (uint32_t)block[i * 4 + 3];
  for (int i = 16; i < 64; ++i) {
    uint32_t s0 = pli_sha256_rotr(w[i - 15], 7) ^ pli_sha256_rotr(w[i - 15], 18) ^
                  (w[i - 15] >> 3);
    uint32_t s1 = pli_sha256_rotr(w[i - 2], 17) ^ pli_sha256_rotr(w[i - 2], 19) ^
                  (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6],
           hh = h[7];
  for (int i = 0; i < 64; ++i) {
    uint32_t S1 = pli_sha256_rotr(e, 6) ^ pli_sha256_rotr(e, 11) ^
                  pli_sha256_rotr(e, 25);
    uint32_t ch = (e & f) ^ ((~e) & g);
    uint32_t temp1 = hh + S1 + ch + pli_sha256_k[i] + w[i];
    uint32_t S0 = pli_sha256_rotr(a, 2) ^ pli_sha256_rotr(a, 13) ^
                  pli_sha256_rotr(a, 22);
    uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
    uint32_t temp2 = S0 + maj;
    hh = g;
    g = f;
    f = e;
    e = d + temp1;
    d = c;
    c = b;
    b = a;
    a = temp1 + temp2;
  }
  h[0] += a;
  h[1] += b;
  h[2] += c;
  h[3] += d;
  h[4] += e;
  h[5] += f;
  h[6] += g;
  h[7] += hh;
}

static void pli_sha256_compute(const uint8_t *data, size_t len, uint8_t digest[32]) {
  uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                   0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
  size_t off = 0;
  while (off + 64 <= len) {
    pli_sha256_compress(h, data + off);
    off += 64;
  }
  uint8_t buf[128];
  size_t rem = len - off;
  pli_memmove(buf, data + off, rem);
  buf[rem++] = 0x80;
  size_t pad = (rem > 56) ? 120 : 56;
  pli_memset(buf + rem, 0, pad - rem);
  uint64_t bits = (uint64_t)len * 8;
  for (int i = 0; i < 8; ++i)
    buf[pad + i] = (uint8_t)(bits >> (56 - i * 8));
  pli_sha256_compress(h, buf);
  if (pad == 120) pli_sha256_compress(h, buf + 64);
  for (int i = 0; i < 8; ++i) {
    digest[i * 4] = (uint8_t)(h[i] >> 24);
    digest[i * 4 + 1] = (uint8_t)(h[i] >> 16);
    digest[i * 4 + 2] = (uint8_t)(h[i] >> 8);
    digest[i * 4 + 3] = (uint8_t)h[i];
  }
}

/* SHA2DIGEST256(src, srclen) -> raw 20-byte digest into dst (dstcap>=20).
 * IBM returns CHAR(20): the first 20 bytes of the 32-byte digest. */
void pli_sha256(char *dst, long long dstcap, const char *src, long long srclen) {
  if (dstcap < 20 || srclen < 0) return;
  uint8_t digest[32];
  pli_sha256_compute((const uint8_t *)src, (size_t)srclen, digest);
  pli_memmove(dst, digest, 20);
}

/* ---------------- UUID4 (version 4, variant 10xx) ---------------- */

static uint64_t pli_uuid4_state;

static void pli_uuid4_seed(void) {
  /* Seed from the platform time seam plus address entropy (deterministic-ish,
   * not cryptographic — see the Wave 1 risks in the implementation plan). */
  uint64_t seed = (uint64_t)pli_plat_time(NULL);
  seed ^= (uint64_t)(uintptr_t)&pli_uuid4_state;
  pli_uuid4_state = seed ? seed : 0x9e3779b97f4a7c15ULL;
}

static uint64_t pli_uuid4_next(void) {
  /* xorshift64* */
  uint64_t x = pli_uuid4_state;
  x ^= x >> 12;
  x ^= x << 25;
  x ^= x >> 27;
  pli_uuid4_state = x;
  return x * 0x2545f4914f6cdd1dULL;
}

/* UUID4() -> 16-byte binary UUID into dst (dstcap>=16). Version 4 = random;
 * variant bits = 10xx (RFC 4122). */
void pli_uuid4(char *dst, long long dstcap) {
  if (dstcap < 16) return;
  if (!pli_uuid4_state) pli_uuid4_seed();
  for (int i = 0; i < 16; ++i)
    dst[i] = (char)(pli_uuid4_next() >> (8 * (i % 8)));
  dst[6] = (dst[6] & 0x0F) | 0x40; /* version 4 */
  dst[8] = (dst[8] & 0x3F) | 0x80; /* variant 10xx */
}
