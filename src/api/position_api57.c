/* position_api57 implementation:
   see position_api57.h. */
#include "position_api57.h"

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

static int bytes_ieq(const char *buf, size_t at,
                     const char *want, size_t n) {
  size_t i;
  for (i = 0; i < n; i++)
    if (ascii_lower((unsigned char)buf[at + i]) !=
        ascii_lower((unsigned char)want[i]))
      return 0;
  return 1;
}

static int is_hex(char c) {
  return (c >= '0' && c <= '9') ||
         (c >= 'a' && c <= 'f') ||
         (c >= 'A' && c <= 'F');
}

/* RFC 2396 3.3 pchar without the
   percent escape: unreserved
   (alphanum, mark) plus the
   segment punctuation. */
static int is_pchar(char c) {
  const char *punct = "-_.!~*'():@&=+$,";
  size_t i;
  if ((c >= '0' && c <= '9') ||
      (c >= 'a' && c <= 'z') ||
      (c >= 'A' && c <= 'Z'))
    return 1;
  for (i = 0; punct[i]; i++)
    if (c == punct[i]) return 1;
  return 0;
}

/* One RFC 2396 segment naming a
   member: pchar and percent
   escapes, then ';' params. An
   empty or param-only segment
   names no member, so it
   declares nothing readable. */
static int segment_ok(const char *buf, size_t lo,
                      size_t hi) {
  size_t i = lo;
  if (i >= hi || buf[i] == ';') return 0;
  while (i < hi) {
    if (buf[i] == '%') {
      if (i + 2 >= hi || !is_hex(buf[i + 1]) ||
          !is_hex(buf[i + 2]))
        return 0;
      i += 3;
    } else if (buf[i] == ';' || is_pchar(buf[i])) {
      i++;
    } else {
      return 0;
    }
  }
  return 1;
}

/* Judge one field value buf[lo..hi): 1 if it is
   exactly one RFC 3648 position instruction
   (first, last, or before/after plus one
   segment), 0 if empty or not exactly one
   valid instruction. */
static int declares_position(const char *buf,
                             size_t lo, size_t hi) {
  size_t i = lo, kw = 0;
  while (i < hi && is_ows(buf[i])) i++;
  while (hi > i && is_ows(buf[hi - 1])) hi--;
  if (hi - i == 5 && bytes_ieq(buf, i, "first", 5))
    return 1;
  if (hi - i == 4 && bytes_ieq(buf, i, "last", 4))
    return 1;
  if (hi - i > 6 && bytes_ieq(buf, i, "before", 6))
    kw = 6;
  else if (hi - i > 5 && bytes_ieq(buf, i, "after", 5))
    kw = 5;
  if (!kw || !is_ows(buf[i + kw])) return 0;
  i += kw;
  while (i < hi && is_ows(buf[i])) i++;
  return segment_ok(buf, i, hi);
}

int tc_api_position_bad_api57(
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
        colon - line == 8 &&
        bytes_ieq(buf, line, "position", 8) &&
        declares_position(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
