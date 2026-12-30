/* if_schedule_tag_match_api60
   implementation: see
   if_schedule_tag_match_api60.h. */
#include "if_schedule_tag_match_api60.h"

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
   exactly one RFC 6638 sec 8.3 opaque-tag (a
   non-empty quoted-string of qdtext / quoted-
   pairs), 0 if empty or not exactly one tag. */
static int declares_tag(const char *buf,
                        size_t lo, size_t hi) {
  size_t i = lo;
  while (i < hi && is_ows(buf[i])) i++;
  while (hi > i && is_ows(buf[hi - 1])) hi--;
  if (hi - i < 3) return 0;
  if (buf[i] != '"' || buf[hi - 1] != '"') return 0;
  i++;
  hi--;
  if (i >= hi) return 0;
  while (i < hi) {
    unsigned char c = (unsigned char)buf[i];
    if (c == '\\') {
      unsigned char d;
      if (i + 1 >= hi) return 0;
      d = (unsigned char)buf[i + 1];
      if (!(d == '\t' || d == ' ' ||
            (d >= 0x21 && d <= 0x7e) || d >= 0x80))
        return 0;
      i += 2;
    } else if (c == '\t' || c == ' ' || c == 0x21 ||
               (c >= 0x23 && c <= 0x5b) ||
               (c >= 0x5d && c <= 0x7e) || c >= 0x80) {
      i++;
    } else {
      return 0;
    }
  }
  return 1;
}

int tc_api_if_schedule_tag_match_bad_api60(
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
                  "if-schedule-tag-match", 21) &&
        declares_tag(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
