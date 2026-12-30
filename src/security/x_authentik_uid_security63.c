/* x_authentik_uid_
   security63 implementation:
   see x_authentik_uid_
   security63.h. */
#include "x_authentik_uid_security63.h"

/* End of the header block: just past
   the first CRLFCRLF or LFLF
   terminator, whichever ends first;
   len if neither. */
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

static int is_alnum(char c) {
  return (c >= 'a' && c <= 'z') ||
         (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9');
}

/* 1 if buf[at..at+n) equals want
   ignoring ASCII case. The caller has
   already checked the length is
   exactly n, so a longer name never
   matches by prefix. */
static int bytes_ieq(const char *buf, size_t at,
                     const char *want, size_t n) {
  size_t i;
  for (i = 0; i < n; i++)
    if (ascii_lower((unsigned char)buf[at + i]) !=
        want[i])
      return 0;
  return 1;
}

/* One uid buf[lo..hi), already
   trimmed: 1..64 bytes of letters,
   digits, '.', '_' and '-', starting
   and ending alphanumeric, never a
   doubled dot. Quoted, spaced or
   list forms are not this shape, so
   they stay inert. */
static int valid_uid(const char *buf,
                     size_t lo, size_t hi) {
  size_t i;
  while (lo < hi && is_ows(buf[lo])) lo++;
  while (hi > lo && is_ows(buf[hi - 1])) hi--;
  if (hi - lo < 1 || hi - lo > 64) return 0;
  if (!is_alnum(buf[lo]) ||
      !is_alnum(buf[hi - 1]))
    return 0;
  for (i = lo; i < hi; i++) {
    char ch = buf[i];
    if (is_alnum(ch) || ch == '_' || ch == '-')
      continue;
    if (ch == '.') {
      if (i > lo && buf[i - 1] == '.') return 0;
      continue;
    }
    return 0;
  }
  return 1;
}

int tc_security63_x_authentik_uid_bad(
    const char *buf, size_t len) {
  size_t end, i;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  /* Header lines start after the
     request line. */
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++;
  while (i < end) {
    size_t line = i, colon, vend, next;
    if (buf[i] == '\n') break;
    if (buf[i] == '\r' && i + 1 < end &&
        buf[i + 1] == '\n')
      break; /* blank CRLF line: over */
    colon = i;
    while (colon < end && buf[colon] != '\n' &&
           buf[colon] != ':')
      colon++;
    vend = colon;
    while (vend < end && buf[vend] != '\n') vend++;
    next = vend < end ? vend + 1 : vend;
    if (vend > line && buf[vend - 1] == '\r') vend--;
    if (colon < end && buf[colon] == ':' &&
        colon - line == 15 &&
        bytes_ieq(buf, line,
                  "x-authentik-uid", 15) &&
        valid_uid(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
