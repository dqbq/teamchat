/* cache_control_api25 implementation: see
   cache_control_api25.h. */
#include "cache_control_api25.h"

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

/* Trim OWS off buf[*lo..*hi). */
static void trim(const char *buf, size_t *lo, size_t *hi) {
  while (*lo < *hi && is_ows(buf[*lo])) (*lo)++;
  while (*hi > *lo && is_ows(buf[*hi - 1])) (*hi)--;
}

/* 1 if the one list element buf[lo..hi) is an
   only-if-cached directive: the directive name
   runs to the first OWS or '=' (an argument,
   token or quoted-string, does not negate the
   declaration), and must match exactly, so a
   longer lookalike name is inert. An empty
   element declares nothing. */
static int only_if_cached(const char *buf, size_t lo,
                          size_t hi) {
  size_t name_end;
  trim(buf, &lo, &hi);
  if (lo >= hi) return 0;
  name_end = lo;
  while (name_end < hi && !is_ows(buf[name_end]) &&
         buf[name_end] != '=')
    name_end++;
  return name_end - lo == 14 &&
         bytes_ieq(buf, lo, "only-if-cached", 14);
}

/* 1 if any top-level list element of the field
   value buf[lo..hi) is only-if-cached. Commas
   inside a quoted-string do not split, so an
   extension value carrying the directive name
   as text cannot forge it; an unterminated
   quote swallows the rest of the value, which
   then declares nothing further. */
static int value_declares(const char *buf, size_t lo,
                          size_t hi) {
  size_t p = lo, elem = lo;
  int in_quote = 0, escaped = 0;
  while (p < hi) {
    char c = buf[p];
    if (in_quote) {
      if (escaped)
        escaped = 0;
      else if (c == '\\')
        escaped = 1;
      else if (c == '"')
        in_quote = 0;
    } else if (c == '"') {
      in_quote = 1;
    } else if (c == ',') {
      if (only_if_cached(buf, elem, p)) return 1;
      elem = p + 1;
    }
    p++;
  }
  return only_if_cached(buf, elem, hi);
}

int tc_api_cache_control_only_if_cached_api25(
    const char *buf, size_t len) {
  size_t end, i;
  if (!buf) return len > 0;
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
        bytes_ieq(buf, line, "cache-control", 13) &&
        value_declares(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
