/* if_modified_since_api29 implementation:
   see if_modified_since_api29.h. */
#include "if_modified_since_api29.h"

static size_t header_block_end(const char *buf,
                               size_t len) {
  size_t i;
  for (i = 0; i < len; i++) {
    if (buf[i] == '\n' && i + 1 < len &&
        buf[i + 1] == '\n')
      return i + 2;
    if (buf[i] == '\r' && i + 3 < len &&
        buf[i + 1] == '\n' && buf[i + 2] == '\r' &&
        buf[i + 3] == '\n')
      return i + 4;
  }
  return len;
}

static int ascii_lower(int c) {
  return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

static int is_ows(char c) { return c == ' ' || c == '\t'; }

/* 1 if buf[at..at+n) equals want[0..n) ignoring
   ASCII case; caller checked lengths match. */
static int bytes_ieq(const char *buf, size_t at,
                     const char *want, size_t n) {
  size_t i;
  for (i = 0; i < n; i++)
    if (ascii_lower((unsigned char)buf[at + i]) !=
        ascii_lower((unsigned char)want[i]))
      return 0;
  return 1;
}

static int is_digit(char c) { return c >= '0' && c <= '9'; }

/* Two digits at buf[at..at+2) as a number, or -1. */
static int num2(const char *buf, size_t at) {
  if (!is_digit(buf[at]) || !is_digit(buf[at + 1]))
    return -1;
  return (buf[at] - '0') * 10 + (buf[at + 1] - '0');
}

/* Four digits at buf[at..at+4) as a number, or -1. */
static int num4(const char *buf, size_t at) {
  int hi = num2(buf, at), lo = num2(buf, at + 2);
  if (hi < 0 || lo < 0) return -1;
  return hi * 100 + lo;
}

/* 1 if buf[at..at+3) is a day name (Mon..Sun). */
static int day_name(const char *buf, size_t at) {
  static const char *names[7] = {
    "mon", "tue", "wed", "thu", "fri", "sat", "sun"
  };
  int i;
  for (i = 0; i < 7; i++)
    if (bytes_ieq(buf, at, names[i], 3)) return 1;
  return 0;
}

/* Full day name at buf[at..): its length, or 0. */
static size_t full_day_name(const char *buf, size_t at,
                            size_t hi) {
  static const char *names[7] = {
    "monday", "tuesday", "wednesday", "thursday",
    "friday", "saturday", "sunday"
  };
  static const size_t lens[7] = {6, 7, 9, 8, 6, 8, 6};
  int i;
  for (i = 0; i < 7; i++)
    if (at + lens[i] <= hi &&
        bytes_ieq(buf, at, names[i], lens[i]))
      return lens[i];
  return 0;
}

/* Month at buf[at..at+3): 1..12, or 0. */
static int month_num(const char *buf, size_t at) {
  static const char *names[12] = {
    "jan", "feb", "mar", "apr", "may", "jun",
    "jul", "aug", "sep", "oct", "nov", "dec"
  };
  int i;
  for (i = 0; i < 12; i++)
    if (bytes_ieq(buf, at, names[i], 3)) return i + 1;
  return 0;
}

/* 1 if day/month/year is a real calendar day.
   year is the full year (RFC 850 two-digit
   years arrive already windowed by caller). */
static int real_day(int day, int month, int year) {
  static const int days[12] = {
    31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
  };
  int max = days[month - 1];
  if (month == 2 &&
      ((year % 4 == 0 && year % 100 != 0) ||
       year % 400 == 0))
    max = 29;
  return day >= 1 && day <= max;
}

/* 1 if buf[at..at+8) is HH:MM:SS in range
   (a leap second, :60, is a valid time). */
static int valid_time(const char *buf, size_t at) {
  int hh = num2(buf, at), mm = num2(buf, at + 3),
      ss = num2(buf, at + 6);
  return buf[at + 2] == ':' && buf[at + 5] == ':' &&
         hh >= 0 && hh <= 23 && mm >= 0 && mm <= 59 &&
         ss >= 0 && ss <= 60;
}

/* IMF-fixdate: "Sun, 06 Nov 1994 08:49:37 GMT"
   (29 bytes, RFC 9110 5.6.7). */
static int imf_fixdate(const char *buf, size_t lo) {
  int day, month, year;
  if (!day_name(buf, lo) || buf[lo + 3] != ',' ||
      buf[lo + 4] != ' ' || buf[lo + 7] != ' ' ||
      buf[lo + 11] != ' ' || buf[lo + 16] != ' ' ||
      buf[lo + 25] != ' ' ||
      !bytes_ieq(buf, lo + 26, "gmt", 3))
    return 0;
  day = num2(buf, lo + 5);
  month = month_num(buf, lo + 8);
  year = num4(buf, lo + 12);
  return month && year >= 0 &&
         real_day(day, month, year) &&
         valid_time(buf, lo + 17);
}

/* RFC 850: "Sunday, 06-Nov-94 08:49:37 GMT".
   The two-digit year is windowed to the most
   recent matching year not over 50 years out
   only far enough to judge Feb 29: years
   ending 00 are leap (2000), so YY%4 decides. */
static int rfc850_date(const char *buf, size_t lo,
                       size_t hi) {
  size_t name = full_day_name(buf, lo, hi), at;
  int day, month, yy;
  if (!name) return 0;
  at = lo + name;
  if (hi - at != 24 || buf[at] != ',' ||
      buf[at + 1] != ' ' || buf[at + 4] != '-' ||
      buf[at + 8] != '-' || buf[at + 11] != ' ' ||
      buf[at + 20] != ' ' ||
      !bytes_ieq(buf, at + 21, "gmt", 3))
    return 0;
  day = num2(buf, at + 2);
  month = month_num(buf, at + 5);
  yy = num2(buf, at + 9);
  return month && yy >= 0 &&
         real_day(day, month, 2000 + yy) &&
         valid_time(buf, at + 12);
}

/* asctime: "Sun Nov  6 08:49:37 1994"
   (24 bytes; the day is space-padded). */
static int asctime_date(const char *buf, size_t lo) {
  int day, month, year;
  if (!day_name(buf, lo) || buf[lo + 3] != ' ' ||
      buf[lo + 7] != ' ' || buf[lo + 10] != ' ' ||
      buf[lo + 19] != ' ')
    return 0;
  if (buf[lo + 8] == ' ' && is_digit(buf[lo + 9]))
    day = buf[lo + 9] - '0';
  else
    day = num2(buf, lo + 8);
  month = month_num(buf, lo + 4);
  year = num4(buf, lo + 20);
  return month && year >= 0 &&
         real_day(day, month, year) &&
         valid_time(buf, lo + 11);
}

/* 1 if the trimmed value buf[lo..hi) is exactly
   one valid HTTP-date in any of the three
   formats a recipient must parse. */
static int valid_http_date(const char *buf, size_t lo,
                           size_t hi) {
  while (lo < hi && is_ows(buf[lo])) lo++;
  while (hi > lo && is_ows(buf[hi - 1])) hi--;
  if (hi - lo == 29) return imf_fixdate(buf, lo);
  if (hi - lo == 24) return asctime_date(buf, lo);
  return rfc850_date(buf, lo, hi);
}

int tc_api_if_modified_since_bad_api29(
    const char *buf, size_t len, int get_method) {
  size_t end, i, vlo = 0, vhi = 0;
  int fields = 0, if_none_match = 0;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  /* RFC 9110 13.1.3: this precondition is
     only for GET/HEAD (HEAD arrives here
     already dispatched as GET); any other
     method MUST ignore it. */
  if (!get_method) return 0;
  end = header_block_end(buf, len);
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++; /* past the request line */
  while (i < end) {
    size_t line = i, colon, vend, next, name_len;
    if (buf[i] == '\n') break;
    if (buf[i] == '\r' && i + 1 < end &&
        buf[i + 1] == '\n')
      break;
    colon = i;
    while (colon < end && buf[colon] != '\n' &&
           buf[colon] != ':')
      colon++;
    vend = colon;
    while (vend < end && buf[vend] != '\n') vend++;
    next = vend < end ? vend + 1 : vend;
    if (vend > line && buf[vend - 1] == '\r') vend--;
    if (colon < end && buf[colon] == ':') {
      name_len = colon - line;
      if (name_len == 13 &&
          bytes_ieq(buf, line, "if-none-match", 13))
        if_none_match = 1;
      else if (name_len == 17 &&
               bytes_ieq(buf, line,
                         "if-modified-since", 17)) {
        fields++;
        vlo = colon + 1;
        vhi = vend;
      }
    }
    i = next;
  }
  /* RFC 9110 13.2.2: If-None-Match shadows
     this precondition; duplicate fields
     combine into a value that is no
     HTTP-date, which 13.1.3 says to
     ignore. */
  if (if_none_match || fields != 1) return 0;
  return valid_http_date(buf, vlo, vhi);
}
