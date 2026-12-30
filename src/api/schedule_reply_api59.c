/* schedule_reply_api59
   implementation: see
   schedule_reply_api59.h. */
#include "schedule_reply_api59.h"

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

/* Judge one field value buf[lo..hi): 1 if it is
   exactly one RFC 6638 sec 8.1 schedule-reply
   instruction (T or F, either case), 0 if
   empty or not exactly one valid instruction. */
static int declares_schedule_reply(
                              const char *buf,
                              size_t lo, size_t hi) {
  size_t i = lo, n;
  int c;
  while (i < hi && is_ows(buf[i])) i++;
  while (hi > i && is_ows(buf[hi - 1])) hi--;
  n = hi - i;
  if (n != 1) return 0;
  c = ascii_lower((unsigned char)buf[i]);
  return c == 't' || c == 'f';
}

int tc_api_schedule_reply_bad_api59(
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
                  "schedule-reply", 14) &&
        declares_schedule_reply(
            buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
