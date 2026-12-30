/* range_api30 implementation: see range_api30.h. */
#include "range_api30.h"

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
static int is_digit(char c) { return c >= '0' && c <= '9'; }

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

/* Compare two digit runs buf[a..ae) and buf[b..be)
   as unsigned integers of any length: strip
   leading zeros, longer wins, then lexicographic.
   Returns -1, 0 or 1. */
static int num_cmp(const char *buf, size_t a, size_t ae,
                   size_t b, size_t be) {
  size_t i;
  while (a < ae && buf[a] == '0') a++;
  while (b < be && buf[b] == '0') b++;
  if (ae - a != be - b) return ae - a > be - b ? 1 : -1;
  for (i = 0; i < ae - a; i++)
    if (buf[a + i] != buf[b + i])
      return buf[a + i] > buf[b + i] ? 1 : -1;
  return 0;
}

/* 1 if one list element buf[lo..hi) (OWS already
   trimmed by caller) is a valid byte range spec:
   "-suffix" with suffix > 0, "first-", or
   "first-last" with first <= last (RFC 9110
   14.1.2). Digits only, no inner spaces. */
static int valid_spec(const char *buf, size_t lo,
                      size_t hi) {
  size_t dash = lo, i;
  while (dash < hi && buf[dash] != '-') dash++;
  if (dash == hi) return 0; /* no dash at all */
  for (i = lo; i < hi; i++)
    if (i != dash && !is_digit(buf[i])) return 0;
  if (dash == lo) { /* suffix form */
    if (dash + 1 == hi) return 0;
    for (i = dash + 1; i < hi; i++)
      if (buf[i] != '0') return 1;
    return 0; /* "-0" is not a valid spec */
  }
  if (dash + 1 == hi) return 1; /* open-ended */
  return num_cmp(buf, lo, dash, dash + 1, hi) <= 0;
}

/* 1 if the trimmed value buf[lo..hi) is exactly
   one valid byte range set: the "bytes" unit
   (any case), "=", then a comma list holding at
   least one valid spec and no invalid element.
   Empty list elements are tolerated (the list
   rule, RFC 9110 5.6.1). Any other unit is a
   range this origin does not understand and
   must ignore, so it is not valid here. */
static int valid_range_set(const char *buf, size_t lo,
                           size_t hi) {
  size_t i;
  int specs = 0;
  while (lo < hi && is_ows(buf[lo])) lo++;
  while (hi > lo && is_ows(buf[hi - 1])) hi--;
  if (hi - lo < 6 || !bytes_ieq(buf, lo, "bytes", 5))
    return 0;
  i = lo + 5;
  while (i < hi && is_ows(buf[i])) i++;
  if (i >= hi || buf[i] != '=') return 0;
  i++;
  for (;;) {
    size_t elo = i, ehi;
    while (i < hi && buf[i] != ',') i++;
    ehi = i;
    while (elo < ehi && is_ows(buf[elo])) elo++;
    while (ehi > elo && is_ows(buf[ehi - 1])) ehi--;
    if (elo < ehi) {
      if (!valid_spec(buf, elo, ehi)) return 0;
      specs++;
    }
    if (i >= hi) break;
    i++; /* past the comma */
  }
  return specs > 0;
}

int tc_api_range_bad_api30(
    const char *buf, size_t len, int get_method) {
  size_t end, i, vlo = 0, vhi = 0;
  int fields = 0, if_range = 0;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  /* Range semantics here are judged only for
     GET/HEAD (HEAD arrives already dispatched
     as GET); any other method lands as before. */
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
      if (name_len == 8 &&
          bytes_ieq(buf, line, "if-range", 8))
        if_range = 1;
      else if (name_len == 5 &&
               bytes_ieq(buf, line, "range", 5)) {
        fields++;
        vlo = colon + 1;
        vhi = vend;
      }
    }
    i = next;
  }
  /* If-Range shadows the range (no validator
     here can be shown to match); duplicate
     fields combine into a value that is no
     range set, which 14.2 says to ignore. */
  if (if_range || fields != 1) return 0;
  return valid_range_set(buf, vlo, vhi);
}
