/* accept_charset_api24 implementation: see
   accept_charset_api24.h. */
#include "accept_charset_api24.h"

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

static int is_tchar(char c) {
  if ((c >= 'a' && c <= 'z') ||
      (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9'))
    return 1;
  switch (c) {
    case '!': case '#': case '$': case '%':
    case '&': case '\'': case '*': case '+':
    case '-': case '.': case '^': case '_':
    case '`': case '|': case '~':
      return 1;
    default:
      return 0;
  }
}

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

/* Trim OWS off buf[*lo..*hi). */
static void trim(const char *buf, size_t *lo, size_t *hi) {
  while (*lo < *hi && is_ows(buf[*lo])) (*lo)++;
  while (*hi > *lo && is_ows(buf[*hi - 1])) (*hi)--;
}

/* qvalue in milli-units 0..1000, or -1 malformed:
   "0"/"1" with an optional fraction of up to
   three digits, all zero after "1" (RFC 9110
   12.4.2), as in api-19/22/23. */
static int parse_q(const char *buf, size_t lo, size_t hi) {
  size_t i;
  int milli, scale = 100;
  if (lo >= hi || (buf[lo] != '0' && buf[lo] != '1'))
    return -1;
  milli = (buf[lo] - '0') * 1000;
  if (lo + 1 == hi) return milli;
  if (buf[lo + 1] != '.' || lo + 2 >= hi ||
      hi - lo > 5)
    return -1;
  for (i = lo + 2; i < hi; i++) {
    if (buf[i] < '0' || buf[i] > '9') return -1;
    if (milli == 1000 && buf[i] != '0') return -1;
    milli += (buf[i] - '0') * scale;
    scale /= 10;
  }
  return milli;
}

/* Judge one list entry buf[lo..hi), folding a
   utf-8/utf8 or star entry into *utf_q /
   *star_q (the highest q wins among duplicates
   of the same specificity, as in api-19/22/23;
   -1 means no such entry seen yet). Returns 0
   when the entry is well-formed (an empty list
   element is ignored), -1 when malformed. The
   charset itself is a token (RFC 7231 5.3.3);
   the only parameter the grammar allows is
   the weight, so a non-q or repeated
   parameter is malformed. */
static int entry(const char *buf, size_t lo, size_t hi,
                 int *utf_q, int *star_q) {
  size_t semi = lo, rlo, rhi, p, i;
  int q = 1000, seen_q = 0;
  trim(buf, &lo, &hi);
  if (lo >= hi) return 0; /* empty list element */
  while (semi < hi && buf[semi] != ';') semi++;
  rlo = lo; rhi = semi; trim(buf, &rlo, &rhi);
  if (rlo >= rhi) return -1;
  for (i = rlo; i < rhi; i++)
    if (!is_tchar(buf[i])) return -1;
  p = semi;
  while (p < hi) {
    size_t eq, plo, phi, vlo, vhi;
    p++; /* past ';' */
    plo = p;
    while (p < hi && buf[p] != ';') p++;
    phi = p; trim(buf, &plo, &phi);
    eq = plo;
    while (eq < phi && buf[eq] != '=') eq++;
    if (eq >= phi) return -1;
    vlo = eq + 1; vhi = phi; phi = eq;
    trim(buf, &plo, &phi); trim(buf, &vlo, &vhi);
    if (phi - plo != 1 ||
        ascii_lower((unsigned char)buf[plo]) != 'q' ||
        seen_q)
      return -1;
    seen_q = 1;
    q = parse_q(buf, vlo, vhi);
    if (q < 0) return -1;
  }
  if (rhi - rlo == 1 && buf[rlo] == '*') {
    if (q > *star_q) *star_q = q;
  } else if ((rhi - rlo == 5 &&
              bytes_ieq(buf, rlo, "utf-8", 5)) ||
             (rhi - rlo == 4 &&
              bytes_ieq(buf, rlo, "utf8", 4))) {
    if (q > *utf_q) *utf_q = q;
  }
  return 0;
}

int tc_api_accept_charset_bad_api24(
    const char *buf, size_t len) {
  size_t end, i;
  int utf_q = -1, star_q = -1;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++; /* past the request line */
  while (i < end) {
    size_t line = i, colon, vend, next, p;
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
    if (colon < end && buf[colon] == ':' &&
        colon - line == 14 &&
        bytes_ieq(buf, line, "accept-charset", 14)) {
      p = colon + 1;
      for (;;) {
        size_t comma = p;
        while (comma < vend && buf[comma] != ',')
          comma++;
        if (entry(buf, p, comma, &utf_q, &star_q) < 0)
          return 1; /* malformed entry */
        if (comma >= vend) break;
        p = comma + 1;
      }
    }
    i = next;
  }
  /* The utf-8 entry is more specific than the
     star: it decides alone when present.
     Otherwise a star decides, and with
     neither, UTF-8 is the disregarded-field
     default (the api-22/23 house rule), so a
     list naming only other charsets still
     answers. Only an explicit exclusion
     is bad. */
  if (utf_q >= 0) return utf_q == 0;
  if (star_q >= 0) return star_q == 0;
  return 0;
}
