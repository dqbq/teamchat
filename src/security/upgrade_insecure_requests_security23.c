/* upgrade_insecure_requests_security23
   implementation: see
   upgrade_insecure_requests_security23.h. */
#include "upgrade_insecure_requests_security23.h"

/* End of the header block: just past the first
   CRLFCRLF or LFLF terminator, whichever ends
   first; len if neither. */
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

/* 1 if buf[at..at+n) equals want ignoring ASCII
   case. The caller has already checked the
   length is exactly n, so a longer token never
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

int tc_security23_upgrade_insecure_requests_bad(
    const char *buf, size_t len) {
  size_t end, i;
  int fields = 0, bad = 0;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  /* Header lines start after the request line. */
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++;
  while (i < end) {
    size_t line = i, colon, vend;
    if (buf[i] == '\n') break; /* blank LF line */
    if (buf[i] == '\r' && i + 1 < end &&
        buf[i + 1] == '\n')
      break; /* blank CRLF line: over */
    colon = i;
    while (colon < end && buf[colon] != '\n' &&
           buf[colon] != ':')
      colon++;
    vend = colon;
    while (vend < end && buf[vend] != '\n') vend++;
    if (vend > line && buf[vend - 1] == '\r') vend--;
    if (colon < end && buf[colon] == ':' &&
        colon - line == 25 &&
        bytes_ieq(buf, line,
                  "upgrade-insecure-requests", 25)) {
      fields++;
      /* Any value reads bad: "1" is navigation-
         only and this POST is fetch-only, so
         even the one browser-legal value proves
         a navigation drive-by whose Fetch
         Metadata was stripped; "0", "?1", empty,
         a list and any other token were already
         forged shapes. */
      bad = 1;
    }
    i = vend;
    while (i < end && buf[i] != '\n') i++;
    if (i < end) i++; /* next line start */
  }
  return bad || fields > 1; /* any field, dup too */
}
