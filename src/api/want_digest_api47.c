/* want_digest_api47
   implementation: see
   want_digest_api47.h. */
#include "want_digest_api47.h"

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

/* RFC 9110 tchar: the characters an algorithm
   token (sha-256, md5, unixsum) may hold. */
static int is_tchar(char c) {
  if ((c >= 'A' && c <= 'Z') ||
      (c >= 'a' && c <= 'z') ||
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

/* Parse one qvalue at buf[*at..hi): "0" or "1",
   optionally "." plus 1..3 digits (all zero
   after a leading 1). On success *at moves past
   it and *positive says whether it exceeds 0.
   Returns 0 if no valid qvalue stands there. */
static int parse_qvalue(const char *buf, size_t *at,
                        size_t hi, int *positive) {
  size_t i = *at, digits = 0;
  *positive = 0;
  if (i >= hi || (buf[i] != '0' && buf[i] != '1'))
    return 0;
  if (buf[i] == '1') *positive = 1;
  i++;
  if (i < hi && buf[i] == '.') {
    i++;
    while (i < hi && buf[i] >= '0' && buf[i] <= '9') {
      if (digits == 3) return 0;
      if (buf[*at] == '1' && buf[i] != '0')
        return 0;
      if (buf[i] != '0') *positive = 1;
      digits++;
      i++;
    }
    if (digits == 0) return 0;
  }
  *at = i;
  return 1;
}

/* Judge one field value buf[lo..hi): 1 if it is
   exactly one valid Want-Digest list (RFC 3230)
   holding a bare algorithm or a positive q
   weight, 0 if empty, all-q=0, or not exactly
   one valid list. */
static int declares_want(const char *buf,
                         size_t lo, size_t hi) {
  int positive = 0, members = 0;
  size_t i = lo;
  while (i < hi && is_ows(buf[i])) i++;
  if (i == hi) return 0;
  for (;;) {
    size_t tok = i;
    int member_positive = 1;
    while (i < hi && is_tchar(buf[i])) i++;
    if (i == tok) return 0;
    members++;
    while (i < hi && is_ows(buf[i])) i++;
    if (i < hi && buf[i] == ';') {
      i++;
      while (i < hi && is_ows(buf[i])) i++;
      if (i >= hi ||
          ascii_lower((unsigned char)buf[i]) != 'q')
        return 0;
      i++;
      while (i < hi && is_ows(buf[i])) i++;
      if (i >= hi || buf[i] != '=') return 0;
      i++;
      while (i < hi && is_ows(buf[i])) i++;
      if (!parse_qvalue(buf, &i, hi,
                        &member_positive))
        return 0;
      while (i < hi && is_ows(buf[i])) i++;
    }
    if (member_positive) positive = 1;
    if (i == hi) break;
    if (buf[i] != ',') return 0;
    i++;
    while (i < hi && is_ows(buf[i])) i++;
    if (i == hi) return 0;
  }
  return members > 0 && positive;
}

int tc_api_want_digest_bad_api47(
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
        colon - line == 11 &&
        bytes_ieq(buf, line,
                  "want-digest", 11) &&
        declares_want(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
