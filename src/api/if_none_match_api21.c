/* if_none_match_api21 implementation: see
   if_none_match_api21.h. */
#include "if_none_match_api21.h"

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

/* etagc (RFC 9110 8.8.3): %x21, %x23-7E, or
   obs-text. DQUOTE (%x22) is the delimiter and
   never part of the opaque value. */
static int is_etagc(unsigned char c) {
  return c == 0x21 || (c >= 0x23 && c <= 0x7e) ||
         c >= 0x80;
}

/* Consume one quoted opaque tag starting at
   buf[*p] (the opening DQUOTE) within
   buf[..hi). Returns 1 and advances *p past
   the closing DQUOTE, or 0 if malformed. A
   comma inside the quotes is etagc, not a
   list separator, so entries are consumed
   whole rather than split on commas. */
static int take_tag(const char *buf, size_t *p,
                    size_t hi) {
  size_t i = *p + 1;
  while (i < hi && buf[i] != '"') {
    if (!is_etagc((unsigned char)buf[i])) return 0;
    i++;
  }
  if (i >= hi) return 0; /* no closing quote */
  *p = i + 1;
  return 1;
}

/* Judge one field value buf[lo..hi), folding
   into *stars and *tags. Returns 0 when the
   value is well-formed, -1 when malformed.
   Empty list elements (stray commas and OWS)
   are ignored per the list rule. */
static int field_value(const char *buf, size_t lo,
                       size_t hi, int *stars,
                       int *tags) {
  size_t p = lo;
  for (;;) {
    while (p < hi && (is_ows(buf[p]) || buf[p] == ','))
      p++;
    if (p >= hi) return 0;
    if (buf[p] == '*') {
      (*stars)++;
      p++;
    } else if (buf[p] == '"') {
      if (!take_tag(buf, &p, hi)) return -1;
      (*tags)++;
    } else if (buf[p] == 'W' && p + 2 < hi &&
               buf[p + 1] == '/' && buf[p + 2] == '"') {
      p += 2;
      if (!take_tag(buf, &p, hi)) return -1;
      (*tags)++;
    } else {
      return -1;
    }
    while (p < hi && is_ows(buf[p])) p++;
    if (p < hi && buf[p] != ',') return -1;
  }
}

int tc_api_if_none_match_verdict_api21(
    const char *buf, size_t len, int get_method) {
  size_t end, i;
  int fields = 0, stars = 0, tags = 0;
  if (!buf) return len > 0 ? 400 : 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++; /* past the request line */
  while (i < end) {
    size_t line = i, colon, vend, next;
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
        colon - line == 13 &&
        bytes_ieq(buf, line, "if-none-match", 13)) {
      fields++;
      if (field_value(buf, colon + 1, vend,
                      &stars, &tags) < 0)
        return 400;
    }
    i = next;
  }
  if (!fields) return 0;
  if (stars > 1 || (stars && tags)) return 400;
  if (stars) return get_method ? 304 : 412;
  if (tags) return 0; /* never matches: proceed */
  return 400; /* field present but empty */
}
