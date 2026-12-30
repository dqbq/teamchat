/* sec_websocket_accept_api38
   implementation: see
   sec_websocket_accept_api38.h. */
#include "sec_websocket_accept_api38.h"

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

/* Base64 sextet value of c (RFC 4648), or -1
   when c is outside the alphabet. Padding is
   not a sextet and is judged separately. */
static int sextet(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

/* 1 if the value buf[lo..hi) is exactly one
   valid Sec-WebSocket-Accept (RFC 6455
   4.2.2): the base64 encoding of a 20-byte
   SHA-1, which is 28 characters -- 27
   sextets then a single "=" -- and the
   final sextet carries only the top four
   bits of its value, the low two being
   pad bits that must be zero. Anything
   else (a wrong length, no or double
   padding, a non-base64 byte, non-zero
   pad bits, an inner space, two proofs)
   names no readable proof. */
static int valid_accept(const char *buf,
                        size_t lo, size_t hi) {
  size_t i;
  while (lo < hi && is_ows(buf[lo])) lo++;
  while (hi > lo && is_ows(buf[hi - 1])) hi--;
  if (hi - lo != 28) return 0;
  if (buf[lo + 27] != '=') return 0;
  for (i = 0; i < 27; i++)
    if (sextet(buf[lo + i]) < 0) return 0;
  return (sextet(buf[lo + 26]) & 0x03) == 0;
}

int tc_api_sec_websocket_accept_bad_api38(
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
        colon - line == 20 &&
        bytes_ieq(buf, line,
                  "sec-websocket-accept", 20) &&
        valid_accept(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
