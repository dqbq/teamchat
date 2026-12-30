/* connection_security29 implementation:
   see connection_security29.h. */
#include "connection_security29.h"

#include <string.h>

/* End of the header block: just past the
   first CRLFCRLF or LFLF terminator,
   whichever ends first; len if neither. */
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

/* 1 if buf[at..at+n) equals want ignoring
   ASCII case. The caller has already
   checked the length is exactly n, so a
   longer token never matches by prefix. */
static int bytes_ieq(const char *buf, size_t at,
                     const char *want, size_t n) {
  size_t i;
  for (i = 0; i < n; i++)
    if (ascii_lower((unsigned char)buf[at + i]) !=
        want[i])
      return 0;
  return 1;
}

/* The benign connection-management tokens,
   by index; every other token -- a field
   name an intermediary would strip, an
   unknown word -- is refused. */
static const char *const benign[] = {
    "keep-alive", "close", "upgrade", "te"};

/* Judge one Connection value buf[at..end):
   a comma-separated token list, optional
   whitespace around tokens and commas.
   seen carries one bit per benign token
   across all fields, so a repeat within
   or across fields is bad. Returns 1 if
   bad. */
static int value_bad(const char *buf, size_t at,
                     size_t end, unsigned *seen) {
  size_t i = at;
  int tokens = 0;
  for (;;) {
    size_t tok, tlen, k;
    int idx = -1;
    while (i < end && (buf[i] == ' ' || buf[i] == '\t'))
      i++;
    tok = i;
    while (i < end && buf[i] != ',' && buf[i] != ' ' &&
           buf[i] != '\t')
      i++;
    tlen = i - tok;
    if (tlen == 0) return 1; /* empty element */
    for (k = 0; k < sizeof benign / sizeof benign[0]; k++)
      if (tlen == strlen(benign[k]) &&
          bytes_ieq(buf, tok, benign[k], tlen))
        idx = (int)k;
    if (idx < 0) return 1; /* sensitive/unknown */
    if (*seen & (1u << idx)) return 1; /* repeat */
    *seen |= 1u << idx;
    tokens++;
    while (i < end && (buf[i] == ' ' || buf[i] == '\t'))
      i++;
    if (i >= end) break;
    if (buf[i] != ',') return 1; /* junk in token */
    i++; /* next element; emptiness judged above */
  }
  return tokens == 0;
}

int tc_security29_connection_bad(
    const char *buf, size_t len) {
  size_t end, i;
  unsigned seen = 0;
  int bad = 0;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  /* Header lines start after the request
     line. */
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++;
  while (i < end) {
    size_t line = i, colon, vend;
    if (buf[i] == '\n') break; /* blank LF */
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
        colon - line == 10 &&
        bytes_ieq(buf, line, "connection", 10) &&
        value_bad(buf, colon + 1, vend, &seen))
      bad = 1;
    i = vend;
    while (i < end && buf[i] != '\n') i++;
    if (i < end) i++; /* next line start */
  }
  return bad;
}
