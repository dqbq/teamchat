/* http2_settings_api45
   implementation: see
   http2_settings_api45.h. */
#include "http2_settings_api45.h"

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

/* base64url alphabet (RFC 4648 5): letters,
   digits, '-' and '_'. '+' and '/' are the
   plain-base64 spellings and '=' is padding;
   none of them is this shape. */
static int is_b64url(char c) {
  return (c >= 'A' && c <= 'Z') ||
         (c >= 'a' && c <= 'z') ||
         (c >= '0' && c <= '9') ||
         c == '-' || c == '_';
}

/* 1 if the value buf[lo..hi) is exactly one
   valid HTTP2-Settings payload (RFC 9113
   3.2): unpadded base64url decoding to a
   whole number of 6-byte SETTINGS entries,
   at least one entry. An unpadded length
   mod 4 of 1 decodes to nothing, so it is
   not this shape; lengths decoding to a
   partial entry (3, 7, 8, 9... bytes) name
   no readable settings either. */
static int declares_settings(const char *buf,
                             size_t lo, size_t hi) {
  size_t i, n, decoded;
  while (lo < hi && is_ows(buf[lo])) lo++;
  while (hi > lo && is_ows(buf[hi - 1])) hi--;
  n = hi - lo;
  if (n == 0) return 0; /* empty: no settings */
  if (n % 4 == 1) return 0;
  for (i = lo; i < hi; i++)
    if (!is_b64url(buf[i])) return 0;
  decoded = (n / 4) * 3;
  if (n % 4 == 2) decoded += 1;
  if (n % 4 == 3) decoded += 2;
  return decoded >= 6 && decoded % 6 == 0;
}

int tc_api_http2_settings_bad_api45(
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
        colon - line == 14 &&
        bytes_ieq(buf, line,
                  "http2-settings", 14) &&
        declares_settings(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
