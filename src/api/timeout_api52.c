/* timeout_api52 implementation:
   see timeout_api52.h. */
#include "timeout_api52.h"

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

/* Judge one list item buf[lo..hi): 1 if it is
   exactly one RFC 4918 time type (Infinite, or
   Second- plus one or more digits), 0 if empty
   or not exactly one valid time type. */
static int item_is_timeout(const char *buf,
                           size_t lo, size_t hi) {
  size_t i = lo, n, j;
  while (i < hi && is_ows(buf[i])) i++;
  while (hi > i && is_ows(buf[hi - 1])) hi--;
  n = hi - i;
  if (n == 8 && bytes_ieq(buf, i, "infinite", 8))
    return 1;
  if (n <= 7 || !bytes_ieq(buf, i, "second-", 7))
    return 0;
  for (j = i + 7; j < hi; j++)
    if (buf[j] < '0' || buf[j] > '9') return 0;
  return 1;
}

/* Judge one field value buf[lo..hi): 1 if any
   comma-list item is a valid time type. */
static int declares_timeout(const char *buf,
                            size_t lo, size_t hi) {
  size_t item = lo, i;
  for (i = lo; i <= hi; i++) {
    if (i == hi || buf[i] == ',') {
      if (item_is_timeout(buf, item, i)) return 1;
      item = i + 1;
    }
  }
  return 0;
}

int tc_api_timeout_bad_api52(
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
        colon - line == 7 &&
        bytes_ieq(buf, line, "timeout", 7) &&
        declares_timeout(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
