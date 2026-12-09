/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* rt_string.c — PL/I runtime library (pli_runtime): string semantics + helpers. */
/* Split from pli_rt.c; pli_rt.h + pli_rt_abi.def stay the single ABI source. */
#include "pli_rt.h"
/* Calendar time routes through pli_plat_time + pli_plat_localtime (the platform seam). */

void pli_assign_char(char *dst, long long dstlen, const char *src, long long srclen) {
  /* A negative length is a caller bug; clamp it, or the size_t cast below
   * turns it into a huge count and the copy runs off the buffer. */
  if (dstlen < 0) dstlen = 0;
  if (srclen < 0) srclen = 0;
  long long n = srclen < dstlen ? srclen : dstlen;
  if (n > 0) pli_memmove(dst, src, (size_t)n);
  if (dstlen > n) pli_memset(dst + n, ' ', (size_t)(dstlen - n));
}

/* Assignment to CHARACTER(n) VARYING: truncate to the maximum length; the
 * caller stores the returned current length. The tail past the live length
 * is blank-filled so a non-VARYING `CHAR(*)` overlay scanning for blanks
 * sees a clean terminator (rule (18)). */
long long pli_assign_varying(char *dstdata, long long cap, const char *src, long long srclen) {
  if (cap < 0) cap = 0;
  if (srclen < 0) srclen = 0;
  long long n = srclen < cap ? srclen : cap;
  if (n > 0) pli_memmove(dstdata, src, (size_t)n);
  if (cap > n) pli_memset(dstdata + n, ' ', (size_t)(cap - n));
  return n;
}

void pli_concat(char *dst, const char *a, long long alen, const char *b, long long blen) {
  if (alen < 0) alen = 0;
  if (blen < 0) blen = 0;
  if (alen > 0) pli_memmove(dst, a, (size_t)alen);
  if (blen > 0) pli_memmove(dst + alen, b, (size_t)blen);
}

/* ISOCHAR(i1, i2) (IBM extension, ADR-193): writes the character(s) whose
   ISO/ASCII code points range from i1 to i2 (inclusive) into dst. */
void pli_isochar(char *dst, long long dstlen, int lo, int hi) {
  long long n = (lo <= hi) ? (long long)(hi - lo + 1) : 0;
  if (n > dstlen) n = dstlen;
  for (long long i = 0; i < n; ++i)
    dst[i] = (char)(lo + (int)i);
  if (dstlen > n) pli_memset(dst + n, ' ', (size_t)(dstlen - n));
}

/* SUBSTR(s, i, n): copy up to n characters of s starting at the 1-based
 * position i, blank-filling the tail. Positions past the end of s clip to
 * blanks (a real compiler would raise SUBSCRIPTRANGE, M3). */
void pli_substr(char *dst, long long dstcap, const char *src, long long srclen,
                long long start, long long len) {
  /* The start position is 1-based. A position below 1 read before the source
   * and left the destination untouched: the copy was skipped and so was the
   * blank fill (n == take), so the result kept stale memory. */
  if (start < 1) start = 1;
  long long n = len < dstcap ? len : dstcap;
  long long avail = srclen - (start - 1);
  if (avail < 0) avail = 0;
  long long take = avail < n ? avail : n;
  if (take > 0) pli_memmove(dst, src + (start - 1), (size_t)take);
  if (n > take) pli_memset(dst + take, ' ', (size_t)(n - take));
}

/* SUBSTR(s, i, n) = v: overwrite n characters of dst starting at the 1-based
 * position i with the first n characters of src, blank-filling the tail when
 * src is shorter than n. Positions past the end of dst clip (SUBSCRIPTRANGE
 * is M3). */
void pli_substr_assign(char *dst, long long dstcap, long long start, long long len,
                        const char *src, long long srclen) {
  if (start < 1) return;
  /* Sanity: ensure dstcap isn't bogus and write region fits inside it. */
  if (dstcap <= 0 || dstcap > 100 * 1024 * 1024)
    pli_signal_error("substr_assign: corrupt dstcap");
  if ((long long)((size_t)dst + (size_t)dstcap) < (size_t)dst)
    pli_signal_error("substr_assign: wraparound in dstcap");
  long long n = len;
  long long space = dstcap - (start - 1);
  if (space <= 0) return;
  if (n > space) n = space;
  long long take = srclen < n ? srclen : n;
  if (take > 0) pli_memmove(dst + (start - 1), src, (size_t)take);
  if (n > take) pli_memset(dst + (start - 1) + take, ' ', (size_t)(n - take));
}

/* SUBSTR(s, i, n) = v on a VARYING target: the same overwrite as above, plus
 * the live length grows when the overlay reaches past it (a gap between the
 * old length and the overlay blank-fills), clipped to the maximum. lenptr
 * points at the i32 length prefix. */
void pli_substr_assign_varying(char *dst, long long dstcap, char *lenptr,
                               long long start, long long len,
                               const char *src, long long srclen) {
  long long old = *(int *)lenptr;
  pli_substr_assign(dst, dstcap, start, len, src, srclen);
  if (start < 1) return;
  if (old < 0) old = 0;
  if (old > dstcap) old = dstcap;
  long long n = len;
  long long space = dstcap - (start - 1);
  if (space <= 0) return;
  if (n > space) n = space;
  if (start - 1 > old) {
    long long fill = start - 1 - old;
    if (fill > 0) pli_memset(dst + old, ' ', (size_t)fill);
  }
  long long end = start - 1 + n;
  if (end > old) *(int *)lenptr = (int)end;
}

void pli_repeat(char *dst, long long dstcap, const char *src, long long srclen,
                long long n) {
  long long out = 0;
  for (long long k = 0; k < n; ++k)
    for (long long i = 0; i < srclen && out < dstcap; ++i) dst[out++] = src[i];
  while (out < dstcap) dst[out++] = ' ';
}

static int pli_rt_bit_at(const char *s, long long i) {
  return (s[i / 8] >> (7 - i % 8)) & 1;
}

static void pli_rt_bit_put(char *s, long long i, int bit) {
  if (bit)
    s[i / 8] = (char)(s[i / 8] | (1 << (7 - i % 8)));
  else
    s[i / 8] = (char)(s[i / 8] & ~(1 << (7 - i % 8)));
}

void pli_bit_repeat(char *dst, long long dstcap, const char *src, long long srclen,
                    long long n) {
  pli_memset(dst, 0, (size_t)((dstcap + 7) / 8));
  if (srclen <= 0) return;
  long long out = 0;
  for (long long k = 0; k < n && out < dstcap; ++k)
    for (long long i = 0; i < srclen && out < dstcap; ++i)
      pli_rt_bit_put(dst, out++, pli_rt_bit_at(src, i));
}

long long pli_bit_assign_varying(char *dst, long long cap, const char *src,
                                 long long srclen, long long srccap) {
  pli_memset(dst, 0, (size_t)((cap + 7) / 8));
  long long n = srclen < cap ? srclen : cap;
  for (long long i = 0; i < n; ++i)
    pli_rt_bit_put(dst, i, i < srccap ? pli_rt_bit_at(src, i) : 0);
  return n < 0 ? 0 : n;
}

/* VERIFY(s, t): 1-based position of the first character of s not in t, or 0
 * if every character of s appears in t (Y33-6003 VERIFY). */
long long pli_verify(const char *s, long long slen, const char *t, long long tlen) {
  for (long long i = 0; i < slen; ++i) {
    long long j = 0;
    while (j < tlen && s[i] != t[j]) ++j;
    if (j == tlen) return i + 1;
  }
  return 0;
}

/* TRANSLATE(s, out, in): copy s, mapping each character that occurs in `in`
 * to the corresponding character of `out`; unmatched characters pass through.
 * `out` is padded with blanks to the length of `in`, so a match past the end
 * of `out` becomes a blank — the rule the inline lowering applies (ADR-273).
 * The result is a fixed string, so the field past the copied text is blank,
 * exactly as the other string built-ins pad their destination. */
void pli_translate(char *dst, long long dstcap, const char *s, long long slen,
                   const char *out, long long outlen, const char *in, long long inlen) {
  long long n = slen < dstcap ? slen : dstcap;
  for (long long i = 0; i < n; ++i) {
    char c = s[i];
    long long k = 0;
    while (k < inlen && c != in[k]) ++k;
    if (k < inlen) c = k < outlen ? out[k] : ' ';
    dst[i] = c;
  }
  if (dstcap > n) pli_memset(dst + n, ' ', (size_t)(dstcap - n));
}

/* TRIM(s[, pad]): copy s minus leading/trailing blanks (or pad-set
 * characters), left-justified and blank-padded to dstcap. A null pad
 * means blanks; an empty pad set trims nothing. */
void pli_trim(char *dst, long long dstcap, const char *s, long long slen,
              const char *pad, long long padlen) {
  long long lo = 0, hi = slen;
  if (!pad) {
    while (lo < hi && s[lo] == ' ')
      ++lo;
    while (hi > lo && s[hi - 1] == ' ')
      --hi;
  } else {
    while (lo < hi && pli_memchr(pad, s[lo], (size_t)padlen))
      ++lo;
    while (hi > lo && pli_memchr(pad, s[hi - 1], (size_t)padlen))
      --hi;
  }
  long long out = 0;
  for (long long i = lo; i < hi && out < dstcap; ++i)
    dst[out++] = s[i];
  while (out < dstcap)
    dst[out++] = ' ';
}

/* TALLY(x, y): non-overlapping occurrences of y in x (Enterprise PL/I:
 * FIXED BINARY(31,0), case-sensitive, zero when absent or null). */
long long pli_tally(const char *x, long long xlen, const char *y, long long ylen) {
  if (ylen <= 0 || xlen < ylen)
    return 0;
  long long n = 0;
  for (long long i = 0; i + ylen <= xlen;) {
    if (pli_memcmp(x + i, y, (size_t)ylen) == 0) {
      ++n;
      i += ylen;
    } else {
      ++i;
    }
  }
  return n;
}

/* UPPERCASE(s): copy s folding a-z to A-Z, blank-padding to dstcap. */
void pli_uppercase(char *dst, long long dstcap, const char *s, long long slen) {
  long long i = 0;
  for (; i < slen && i < dstcap; ++i) {
    char c = s[i];
    if (c >= 'a' && c <= 'z')
      c = (char)(c - 'a' + 'A');
    dst[i] = c;
  }
  while (i < dstcap)
    dst[i++] = ' ';
}

/* HIGH(n): n copies of the highest collating character (0xFF). */
void pli_high(char *dst, long long n) { pli_memset(dst, 0xFF, (size_t)n); }

/* LOW(n): n copies of the lowest collating character (0x00). */
void pli_low(char *dst, long long n) { pli_memset(dst, 0x00, (size_t)n); }

/* DATE(): write the current local date as 'YYYYMMDD'. */
void pli_date(char *buf, long long cap) {
  time_t now = pli_plat_time(NULL);
  union { struct tm t; char _pad[64]; } tmv;
  pli_plat_localtime(&now, &tmv.t);
  char tmp[16];
  int n = 0;
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_year + 1900, 4);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_mon + 1, 2);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_mday, 2);
  long long i = 0;
  for (; i < cap && i < n; ++i) buf[i] = tmp[i];
  for (; i < cap; ++i) buf[i] = ' ';
}

/* TIME(): write the current local time as 'HHMMSS'. */
void pli_time(char *buf, long long cap) {
  time_t now = pli_plat_time(NULL);
  union { struct tm t; char _pad[64]; } tmv;
  pli_plat_localtime(&now, &tmv.t);
  char tmp[16];
  int n = 0;
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_hour, 2);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_min, 2);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_sec, 2);
  long long i = 0;
  for (; i < cap && i < n; ++i) buf[i] = tmp[i];
  for (; i < cap; ++i) buf[i] = ' ';
}

/* DATETIME(): write the current local date and time as 'YYYYMMDDHHMMSS' (14 chars). */
void pli_datetime(char *buf, long long cap) {
  time_t now = pli_plat_time(NULL);
  union { struct tm t; char _pad[64]; } tmv;
  pli_plat_localtime(&now, &tmv.t);
  char tmp[32];
  int n = 0;
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_year + 1900, 4);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_mon + 1, 2);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_mday, 2);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_hour, 2);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_min, 2);
  n += pli_fmt_pad(tmp + n, sizeof tmp - (size_t)n, tmv.t.tm_sec, 2);
  long long i = 0;
  for (; i < cap && i < n; ++i) buf[i] = tmp[i];
  for (; i < cap; ++i) buf[i] = ' ';
}

/* Comparison of character data: the shorter operand is notionally extended
 * with blanks on the right. */
int pli_cmp_char(const char *a, long long alen, const char *b, long long blen) {
  long long n = alen > blen ? alen : blen;
  for (long long i = 0; i < n; ++i) {
    unsigned char ca = i < alen ? (unsigned char)a[i] : (unsigned char)' ';
    unsigned char cb = i < blen ? (unsigned char)b[i] : (unsigned char)' ';
    if (ca != cb) return ca < cb ? -1 : 1;
  }
  return 0;
}

/* INDEX(s1, s2): 1-based position of the first occurrence of s2 within s1, or
 * 0 if not present. An empty s2 matches at position 1 (Y33-6003 INDEX). */
long long pli_index(const char *a, long long alen, const char *b, long long blen) {
  if (blen <= 0) return 1;
  if (blen > alen) return 0;
  for (long long i = 0; i + blen <= alen; ++i) {
    long long j = 0;
    while (j < blen && a[i + j] == b[j]) ++j;
    if (j == blen) return i + 1;
  }
  return 0;
}


/* LOWERCASE(s): copy s folding A-Z to a-z, blank-padding to dstcap. */
void pli_lowercase(char *dst, long long dstcap, const char *s, long long slen) {
  long long i = 0;
  for (; i < slen && i < dstcap; ++i) {
    char c = s[i];
    if (c >= 'A' && c <= 'Z')
      c = (char)(c - 'A' + 'a');
    dst[i] = c;
  }
  while (i < dstcap)
    dst[i++] = ' ';
}

/* CENTER(s, w): center s in a field of w blanks (extra pad goes right),
 * truncating on the right when s is longer; blank-pad dst to dstcap. */
void pli_center(char *dst, long long dstcap, const char *s, long long slen, long long w) {
  if (w < 0)
    w = 0;
  long long field = w < dstcap ? w : dstcap;
  long long take = slen < field ? slen : field;
  long long left = (field - take) / 2;
  long long i = 0;
  for (; i < left; ++i)
    dst[i] = ' ';
  for (long long k = 0; k < take; ++k)
    dst[i++] = s[k];
  while (i < field)
    dst[i++] = ' ';
  while (i < dstcap)
    dst[i++] = ' ';
}

/* SEARCH(s, t, start): 1-based position of the first character of s at or
 * after start that occurs in t, or 0 (complement of VERIFY). */
long long pli_search(const char *s, long long slen, const char *t, long long tlen,
                     long long start) {
  if (start < 1)
    start = 1;
  for (long long i = start - 1; i < slen; ++i)
    for (long long j = 0; j < tlen; ++j)
      if (s[i] == t[j])
        return i + 1;
  return 0;
}

/* VERIFY(s, t, start): 3-arg form — first position at or after start whose
 * character is absent from t, or 0. */
long long pli_verify_from(const char *s, long long slen, const char *t, long long tlen,
                           long long start) {
  if (start < 1)
    start = 1;
  for (long long i = start - 1; i < slen; ++i) {
    long long j = 0;
    while (j < tlen && s[i] != t[j])
      ++j;
    if (j == tlen)
      return i + 1;
  }
  return 0;
}

/* RANK(c): code point of the first character, 0 when empty. */
long long pli_rank(const char *s, long long slen) {
  return slen > 0 ? (unsigned char)s[0] : 0;
}

/* COLLATE(n): the character with code n mod 256, blank-padding the tail. */
void pli_collate(char *dst, long long dstcap, long long n) {
  if (dstcap > 0)
    dst[0] = (char)(n & 0xFF);
  for (long long i = 1; i < dstcap; ++i)
    dst[i] = ' ';
}

/* REVERSE(s): mirror the string (libnet hostname check); blank-pad dst. */
void pli_reverse(char *dst, long long dstcap, const char *s, long long slen) {
  long long n = slen < dstcap ? slen : dstcap;
  for (long long i = 0; i < n; ++i)
    dst[i] = s[slen - 1 - i];
  while (n < dstcap)
    dst[n++] = ' ';
}
