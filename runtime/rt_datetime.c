/* SPDX-License-Identifier: Apache-2.0 */
/* Copyright 2026 Ross S. - pli-llvm: a PL/I compiler targeting LLVM */
/* rt_datetime.c — ADDDAYS / DAYSDIFF / ISLEAP / LASTDAY / WEEKDAY.
 *
 * Dates are 'YYYYMMDD' character strings. Day counting uses Howard Hinnant's
 * public-domain civil-days algorithm (days_from_civil / civil_from_days). */
#include "pli_rt.h"

/* Forward declarations: civil-days algorithm (defined at the bottom). */
static long long days_from_civil(int y, unsigned m, unsigned d);
static void civil_from_days(long long z, int *y, unsigned *m, unsigned *d);

static int days_in_month(int y, int m) {
  static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
  return d[m - 1];
}

/* Parse 'YYYYMMDD' (len>=8, all digits) into y/m/d; returns 0 on success. */
static int parse_ymd(const char *s, long long len, int *y, int *m, int *d) {
  if (len < 8) return -1;
  for (int i = 0; i < 8; ++i)
    if (s[i] < '0' || s[i] > '9') return -1;
  *y = (s[0] - '0') * 1000 + (s[1] - '0') * 100 + (s[2] - '0') * 10 + (s[3] - '0');
  *m = (s[4] - '0') * 10 + (s[5] - '0');
  *d = (s[6] - '0') * 10 + (s[7] - '0');
  if (*y < 1 || *m < 1 || *m > 12 || *d < 1 || *d > days_in_month(*y, *m)) return -1;
  return 0;
}

static void fmt_ymd(char *dst, int y, int m, int d) {
  dst[0] = '0' + y / 1000;
  dst[1] = '0' + (y / 100) % 10;
  dst[2] = '0' + (y / 10) % 10;
  dst[3] = '0' + y % 10;
  dst[4] = '0' + m / 10;
  dst[5] = '0' + m % 10;
  dst[6] = '0' + d / 10;
  dst[7] = '0' + d % 10;
}

void pli_adddays(char *dst, long long dstcap, const char *date, long long datelen,
                 long long days) {
  int y, m, d;
  if (dstcap < 8 || parse_ymd(date, datelen, &y, &m, &d) != 0) {
    /* blank-fill on bad input */
    if (dstcap > 0) pli_memset(dst, ' ', (size_t)dstcap);
    return;
  }
  long long z = days_from_civil(y, m, d) + days;
  civil_from_days(z, &y, (unsigned *)&m, (unsigned *)&d);
  fmt_ymd(dst, y, m, d);
  for (int i = 8; i < dstcap; ++i) dst[i] = ' ';
}

long long pli_daysdiff(const char *d1, long long l1, const char *d2, long long l2) {
  int y1, m1, d1_, y2, m2, d2_;
  if (parse_ymd(d1, l1, &y1, &m1, &d1_) != 0 || parse_ymd(d2, l2, &y2, &m2, &d2_) != 0)
    return 0;
  return days_from_civil(y1, m1, d1_) - days_from_civil(y2, m2, d2_);
}

int pli_isleap(const char *date, long long datelen) {
  int y, m, d;
  if (parse_ymd(date, datelen, &y, &m, &d) != 0) return 0;
  return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

void pli_lastday(char *dst, long long dstcap, const char *date, long long datelen) {
  int y, m, d;
  if (dstcap < 8 || parse_ymd(date, datelen, &y, &m, &d) != 0) {
    if (dstcap > 0) pli_memset(dst, ' ', (size_t)dstcap);
    return;
  }
  d = days_in_month(y, m);
  fmt_ymd(dst, y, m, d);
  for (int i = 8; i < dstcap; ++i) dst[i] = ' ';
}

int pli_weekday(const char *date, long long datelen) {
  /* 1 = Monday ... 7 = Sunday (IBM convention). */
  int y, m, d;
  if (parse_ymd(date, datelen, &y, &m, &d) != 0) return 0;
  long long z = days_from_civil(y, m, d);
  return (int)(((z + 3) % 7) + 1);
}

/* ---------------- civil-days algorithm (public domain, H. Hinnant) ---------------- */

static long long days_from_civil(int y, unsigned m, unsigned d) {
  y -= m <= 2;
  long long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);          // [0, 399]
  unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;  // [0, 365]
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;           // [0, 146096]
  return era * 146097 + (long long)doe - 719468;
}

static void civil_from_days(long long z, int *y, unsigned *m, unsigned *d) {
  z += 719468;
  long long era = (z >= 0 ? z : z - 146096) / 146097;
  unsigned doe = (unsigned)(z - era * 146097);       // [0, 146096]
  unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;  // [0, 399]
  int yy = (int)yoe + (int)(era * 400);
  unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);  // [0, 365]
  unsigned mp = (5 * doy + 2) / 153;                   // [0, 11]
  unsigned day = doy - (153 * mp + 2) / 5 + 1;         // [1, 31]
  unsigned month = mp + (mp < 10 ? 3 : -9);            // [1, 12]
  *y = yy + (month <= 2);
  *m = month;
  *d = day;
}
