/* trailer_api31 implementation: see
   trailer_api31.h. */
#include "trailer_api31.h"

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

/* RFC 9110 5.6.2 tchar: a field-name is a token. */
static int is_tchar(char c) {
  if ((c >= 'a' && c <= 'z') ||
      (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9'))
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

/* 1 if the value buf[lo..hi) is exactly one
   valid field-name list: a comma list holding
   at least one token and no non-token element.
   Empty list elements are tolerated (the list
   rule, RFC 9110 5.6.1). */
static int valid_name_list(const char *buf,
                           size_t lo, size_t hi) {
  size_t i = lo;
  int names = 0;
  for (;;) {
    size_t elo = i, ehi, j;
    while (i < hi && buf[i] != ',') i++;
    ehi = i;
    while (elo < ehi && is_ows(buf[elo])) elo++;
    while (ehi > elo && is_ows(buf[ehi - 1])) ehi--;
    if (elo < ehi) {
      for (j = elo; j < ehi; j++)
        if (!is_tchar(buf[j])) return 0;
      names++;
    }
    if (i >= hi) break;
    i++; /* past the comma */
  }
  return names > 0;
}

int tc_api_trailer_bad_api31(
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
        bytes_ieq(buf, line, "trailer", 7) &&
        valid_name_list(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
