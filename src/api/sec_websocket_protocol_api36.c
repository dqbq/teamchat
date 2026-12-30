/* sec_websocket_protocol_api36
   implementation: see
   sec_websocket_protocol_api36.h. */
#include "sec_websocket_protocol_api36.h"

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

/* RFC 9110 tchar: the bytes a token
   (RFC 6455 subprotocol) may carry. */
static int is_tchar(char c) {
  if ((c >= '0' && c <= '9') ||
      (c >= 'A' && c <= 'Z') ||
      (c >= 'a' && c <= 'z'))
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

/* 1 if the value buf[lo..hi) is one valid
   subprotocol list (RFC 6455 4.1): a "#"
   list of tokens, empty elements tolerated,
   at least one token named. Anything else
   (empty, a quoted name, an inner space, a
   parameter, a slash, any non-tchar byte)
   names no readable subprotocol. */
static int valid_list(const char *buf,
                      size_t lo, size_t hi) {
  size_t i = lo;
  int named = 0;
  for (;;) {
    size_t start;
    while (i < hi && is_ows(buf[i])) i++;
    start = i;
    while (i < hi && is_tchar(buf[i])) i++;
    if (i > start) named = 1;
    while (i < hi && is_ows(buf[i])) i++;
    if (i == hi) return named;
    if (buf[i] != ',') return 0;
    i++;
  }
}

int tc_api_sec_websocket_protocol_bad_api36(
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
        colon - line == 22 &&
        bytes_ieq(buf, line,
                  "sec-websocket-protocol", 22) &&
        valid_list(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
