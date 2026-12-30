/* x_auth_request_email_security47
   implementation: see
   x_auth_request_email_security47.h. */
#include "x_auth_request_email_security47.h"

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

static int is_alpha(char c) {
  return (c >= 'a' && c <= 'z') ||
         (c >= 'A' && c <= 'Z');
}

static int is_digit(char c) {
  return c >= '0' && c <= '9';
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

/* Local part buf[lo..hi): 1..64 bytes
   of letters, digits and the plain
   atext specials, dots only inner
   and never doubled. Quoted forms
   are not this shape. */
static int valid_local(const char *buf,
                       size_t lo, size_t hi) {
  size_t i;
  if (hi - lo < 1 || hi - lo > 64) return 0;
  if (buf[lo] == '.' || buf[hi - 1] == '.')
    return 0;
  for (i = lo; i < hi; i++) {
    char c = buf[i];
    if (is_alpha(c) || is_digit(c)) continue;
    if (c == '.') {
      if (i > lo && buf[i - 1] == '.') return 0;
      continue;
    }
    if (c == '!' || c == '#' || c == '$' ||
        c == '%' || c == '&' || c == '\'' ||
        c == '*' || c == '+' || c == '-' ||
        c == '/' || c == '=' || c == '?' ||
        c == '^' || c == '_' || c == '`' ||
        c == '{' || c == '|' || c == '}' ||
        c == '~')
      continue;
    return 0;
  }
  return 1;
}

/* Dotted domain buf[lo..hi): at least
   two labels of letters, digits and
   inner hyphens, each 1..63 bytes,
   the last label at least two
   letters and nothing else. Address
   literals are not this shape. */
static int valid_domain(const char *buf,
                        size_t lo, size_t hi) {
  size_t i = lo, label = lo;
  int labels = 0;
  if (hi - lo < 4 || hi - lo > 253) return 0;
  for (i = lo; i <= hi; i++) {
    if (i == hi || buf[i] == '.') {
      size_t j, n = i - label;
      int last = i == hi;
      if (n < 1 || n > 63) return 0;
      if (buf[label] == '-' ||
          buf[i - 1] == '-')
        return 0;
      if (last && n < 2) return 0;
      for (j = label; j < i; j++) {
        if (last) {
          if (!is_alpha(buf[j])) return 0;
        } else if (!is_alpha(buf[j]) &&
                   !is_digit(buf[j]) &&
                   buf[j] != '-')
          return 0;
      }
      labels++;
      label = i + 1;
    }
  }
  return labels >= 2;
}

/* 1 if buf[lo..hi), trimmed of OWS,
   is exactly one plain email
   address: one '@' joining a valid
   local part and a valid domain. */
static int valid_email(const char *buf,
                       size_t lo, size_t hi) {
  size_t i, at = hi;
  int ats = 0;
  while (lo < hi && is_ows(buf[lo])) lo++;
  while (hi > lo && is_ows(buf[hi - 1])) hi--;
  if (hi - lo < 6 || hi - lo > 254) return 0;
  for (i = lo; i < hi; i++)
    if (buf[i] == '@') {
      ats++;
      at = i;
    }
  if (ats != 1) return 0;
  return valid_local(buf, lo, at) &&
         valid_domain(buf, at + 1, hi);
}

int tc_security47_x_auth_request_email_bad(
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
        colon - line == 20 &&
        bytes_ieq(buf, line,
                  "x-auth-request-email", 20) &&
        valid_email(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
