/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* rt_encoding.c — HEXENCODE / HEXENCODE8 / MEMUVALID8 runtime helpers. */
#include "pli_rt.h"

static const char hexchars[] = "0123456789ABCDEF";

/* HEXENCODE(s): dst[2*i] = hi/lo nibble of s[i], blank-pad to dstcap. */
void pli_hexencode(char *dst, long long dstcap, const char *src, long long srclen) {
  if (dstcap < 0) dstcap = 0;
  if (srclen < 0) srclen = 0;
  long long i = 0, o = 0;
  for (; i < srclen && o + 1 < dstcap; ++i) {
    unsigned char c = (unsigned char)src[i];
    dst[o++] = hexchars[c >> 4];
    dst[o++] = hexchars[c & 0x0F];
  }
  while (o < dstcap) dst[o++] = ' ';
}

/* HEXENCODE8(s): same hex emit, documented as a UTF-8 source. */
void pli_hexencode8(char *dst, long long dstcap, const char *src, long long srclen) {
  pli_hexencode(dst, dstcap, src, srclen);
}

/* MEMUVALID8(s): 1 iff src[0..srclen) is well-formed UTF-8, else 0. */
int pli_memuvalid8(const char *src, long long srclen) {
  if (srclen < 0) srclen = 0;
  long long i = 0;
  while (i < srclen) {
    unsigned char c = (unsigned char)src[i++];
    if (c < 0x80) continue; /* 1-byte */
    if ((c & 0xE0) == 0xC0) { /* 2-byte */
      if (i + 1 > srclen || (src[i] & 0xC0) != 0x80) return 0;
      i += 1;
      continue;
    }
    if ((c & 0xF0) == 0xE0) { /* 3-byte */
      if (i + 2 > srclen || (src[i] & 0xC0) != 0x80 || (src[i + 1] & 0xC0) != 0x80)
        return 0;
      i += 2;
      continue;
    }
    if ((c & 0xF8) == 0xF0) { /* 4-byte */
      if (i + 3 > srclen || (src[i] & 0xC0) != 0x80 || (src[i + 1] & 0xC0) != 0x80 ||
          (src[i + 2] & 0xC0) != 0x80)
        return 0;
      i += 3;
      continue;
    }
    return 0;
  }
  return 1;
}
