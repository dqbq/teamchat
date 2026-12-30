/* fetch_mode_security19 implementation:
   see fetch_mode_security19.h. */
#include "fetch_mode_security19.h"

/* End of the header block: just past the first CRLFCRLF
   or LFLF terminator, whichever ends first; len if
   neither. */
static size_t header_block_end(const char *buf, size_t len) {
  size_t i;
  for (i = 0; i < len; i++) {
    if (buf[i] == '\n' && i + 1 < len && buf[i + 1] == '\n')
      return i + 2;
    if (buf[i] == '\r' && i + 3 < len && buf[i + 1] == '\n' &&
        buf[i + 2] == '\r' && buf[i + 3] == '\n')
      return i + 4;
  }
  return len;
}

static int ascii_lower(int c) {
  return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

/* 1 if buf[at..at+n) equals want ignoring ASCII case.
   The caller has already checked the length is exactly
   n, so a longer token never matches by prefix. */
static int bytes_ieq(const char *buf, size_t at,
                     const char *want, size_t n) {
  size_t i;
  for (i = 0; i < n; i++)
    if (ascii_lower((unsigned char)buf[at + i]) != want[i])
      return 0;
  return 1;
}

int tc_security19_fetch_mode_bad(const char *buf, size_t len) {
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
    size_t line = i, colon, vend, v;
    if (buf[i] == '\n') break; /* blank LF line: over */
    if (buf[i] == '\r' && i + 1 < end && buf[i + 1] == '\n')
      break; /* blank CRLF line: over */
    colon = i;
    while (colon < end && buf[colon] != '\n' &&
           buf[colon] != ':')
      colon++;
    vend = colon;
    while (vend < end && buf[vend] != '\n') vend++;
    if (vend > line && buf[vend - 1] == '\r') vend--;
    if (colon < end && buf[colon] == ':' &&
        colon - line == 14 &&
        bytes_ieq(buf, line, "sec-fetch-mode", 14)) {
      fields++;
      /* Trim surrounding SP/HTAB; what remains must be
         exactly "cors" (4) or "same-origin" (11), so
         an empty value, a list, parameters, "navigate",
         "no-cors", "websocket" and any other token
         read bad. */
      v = colon + 1;
      while (v < vend && (buf[v] == ' ' || buf[v] == '\t'))
        v++;
      while (vend > v &&
             (buf[vend - 1] == ' ' || buf[vend - 1] == '\t'))
        vend--;
      if (!((vend - v == 4 &&
             bytes_ieq(buf, v, "cors", 4)) ||
            (vend - v == 11 &&
             bytes_ieq(buf, v, "same-origin", 11))))
        bad = 1;
    }
    i = vend;
    while (i < end && buf[i] != '\n') i++;
    if (i < end) i++; /* next line start */
  }
  return bad || fields > 1; /* duplicate, even if legal */
}
