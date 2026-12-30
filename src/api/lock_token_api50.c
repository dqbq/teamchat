/* lock_token_api50
   implementation: see
   lock_token_api50.h. */
#include "lock_token_api50.h"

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

static int is_alpha(unsigned char c) {
  return (c >= 'A' && c <= 'Z') ||
         (c >= 'a' && c <= 'z');
}

static int is_scheme_char(unsigned char c) {
  return is_alpha(c) || (c >= '0' && c <= '9') ||
         c == '+' || c == '-' || c == '.';
}

/* RFC 3986 URI characters past the scheme:
   unreserved / reserved / pct-encoded "%".
   Space, DQUOTE, "<", ">", "\\", "^", "`",
   "{", "|", "}" and controls break the URI. */
static int is_uri_char(unsigned char c) {
  if (is_alpha(c) || (c >= '0' && c <= '9'))
    return 1;
  switch (c) {
    case '-': case '.': case '_': case '~':
    case ':': case '/': case '?': case '#':
    case '[': case ']': case '@': case '!':
    case '$': case '&': case '\'': case '(':
    case ')': case '*': case '+': case ',':
    case ';': case '=': case '%':
      return 1;
    default:
      return 0;
  }
}

/* Judge one field value buf[lo..hi): 1 if it is
   exactly one valid Coded-URL (RFC 4918 10.5,
   the Lock-Token value), 0 if empty or not
   exactly one valid Coded-URL. */
static int declares_token(const char *buf,
                          size_t lo, size_t hi) {
  size_t i = lo, scheme;
  while (i < hi && is_ows(buf[i])) i++;
  if (i >= hi || buf[i] != '<') return 0;
  i++;
  if (i >= hi || !is_alpha((unsigned char)buf[i]))
    return 0;
  scheme = i;
  while (i < hi &&
         is_scheme_char((unsigned char)buf[i]))
    i++;
  if (i == scheme || i >= hi || buf[i] != ':')
    return 0;
  i++; /* past scheme colon */
  if (i >= hi || buf[i] == '>') return 0;
  while (i < hi && buf[i] != '>') {
    if (!is_uri_char((unsigned char)buf[i]))
      return 0;
    i++;
  }
  if (i >= hi) return 0; /* unterminated */
  i++;                   /* past closing bracket */
  while (i < hi && is_ows(buf[i])) i++;
  return i == hi;
}

int tc_api_lock_token_bad_api50(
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
        colon - line == 10 &&
        bytes_ieq(buf, line,
                  "lock-token", 10) &&
        declares_token(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
