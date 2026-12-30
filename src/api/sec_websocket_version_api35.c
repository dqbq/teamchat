/* sec_websocket_version_api35
   implementation: see
   sec_websocket_version_api35.h. */
#include "sec_websocket_version_api35.h"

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

/* 1 if the value buf[lo..hi) is exactly one
   decimal version number (RFC 6455 4.1, e.g.
   "13"): one or more ASCII digits and nothing
   else once optional whitespace is trimmed.
   Anything else (empty, a sign, a fraction, a
   comma list, an inner space, a non-digit byte)
   names no readable version. The number is
   never parsed, so no length can overflow. */
static int valid_version(const char *buf,
                         size_t lo, size_t hi) {
  size_t i;
  while (lo < hi && is_ows(buf[lo])) lo++;
  while (hi > lo && is_ows(buf[hi - 1])) hi--;
  if (lo == hi) return 0;
  for (i = lo; i < hi; i++)
    if (buf[i] < '0' || buf[i] > '9') return 0;
  return 1;
}

int tc_api_sec_websocket_version_bad_api35(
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
        colon - line == 21 &&
        bytes_ieq(buf, line,
                  "sec-websocket-version", 21) &&
        valid_version(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
