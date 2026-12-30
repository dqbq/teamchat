/* te_api41 implementation:
   see te_api41.h. */
#include "te_api41.h"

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

/* RFC 9110 token characters. */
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

/* Judge one TE field value buf[lo..hi): 1 if it
   is a valid t-codings list (RFC 9110 10.1.4:
   "#" list of token codings with optional
   parameters; empty elements tolerated) naming
   a coding other than "trailers". A malformed
   element makes the whole field unreadable, so
   it is inert (0) rather than refused on a
   guess; trailers-only is 0. */
static int declares_coding(const char *buf,
                           size_t lo, size_t hi) {
  int bad = 0;
  while (lo < hi) {
    size_t tok, tend;
    while (lo < hi && is_ows(buf[lo])) lo++;
    if (lo >= hi) break;
    if (buf[lo] == ',') { lo++; continue; }
    tok = lo;
    while (lo < hi && is_tchar(buf[lo])) lo++;
    tend = lo;
    if (tend == tok) return 0; /* no token */
    while (lo < hi && is_ows(buf[lo])) lo++;
    if (lo < hi && buf[lo] == ';') {
      /* Parameters run to the next element. */
      while (lo < hi && buf[lo] != ',') lo++;
    }
    if (lo < hi && buf[lo] != ',')
      return 0; /* junk after the token */
    if (!(tend - tok == 8 &&
          bytes_ieq(buf, tok, "trailers", 8)))
      bad = 1;
    if (lo < hi) lo++; /* past the comma */
  }
  return bad;
}

int tc_api_te_bad_api41(const char *buf, size_t len) {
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
        colon - line == 2 &&
        bytes_ieq(buf, line, "te", 2) &&
        declares_coding(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
