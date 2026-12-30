/* ordering_type_api58
   implementation: see
   ordering_type_api58.h. */
#include "ordering_type_api58.h"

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

static int is_alpha(char c) {
  return (c >= 'a' && c <= 'z') ||
         (c >= 'A' && c <= 'Z');
}

static int is_digit(char c) {
  return c >= '0' && c <= '9';
}

static int is_hex(char c) {
  return is_digit(c) ||
         (c >= 'a' && c <= 'f') ||
         (c >= 'A' && c <= 'F');
}

/* RFC 2396 uric without the
   percent escape: reserved
   plus unreserved (alphanum
   and mark). '#' is excluded:
   a fragment is not part of
   an absoluteURI. */
static int is_uric(char c) {
  const char *punct = ";/?:@&=+$,-_.!~*'()";
  size_t i;
  if (is_alpha(c) || is_digit(c)) return 1;
  for (i = 0; punct[i]; i++)
    if (c == punct[i]) return 1;
  return 0;
}

/* Judge one field value buf[lo..hi): 1 if it is
   exactly one RFC 2396 absoluteURI -- scheme
   (alpha, then alphanum or + - .) and ':' and a
   non-empty hier_part or opaque_part of uric
   and percent escapes -- 0 if empty or not
   exactly one such value. */
static int declares_ordering_type(const char *buf,
                                  size_t lo,
                                  size_t hi) {
  size_t i = lo;
  while (i < hi && is_ows(buf[i])) i++;
  while (hi > i && is_ows(buf[hi - 1])) hi--;
  if (i >= hi || !is_alpha(buf[i])) return 0;
  i++;
  while (i < hi && (is_alpha(buf[i]) ||
                    is_digit(buf[i]) ||
                    buf[i] == '+' ||
                    buf[i] == '-' ||
                    buf[i] == '.'))
    i++;
  if (i >= hi || buf[i] != ':') return 0;
  i++;
  if (i >= hi) return 0;
  while (i < hi) {
    if (buf[i] == '%') {
      if (i + 2 >= hi || !is_hex(buf[i + 1]) ||
          !is_hex(buf[i + 2]))
        return 0;
      i += 3;
    } else if (is_uric(buf[i])) {
      i++;
    } else {
      return 0;
    }
  }
  return 1;
}

int tc_api_ordering_type_bad_api58(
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
        bytes_ieq(buf, line, "ordering-type", 13) &&
        declares_ordering_type(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
