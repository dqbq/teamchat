/* sec_websocket_extensions_api37
   implementation: see
   sec_websocket_extensions_api37.h. */
#include "sec_websocket_extensions_api37.h"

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

/* RFC 9110 tchar: the bytes a token
   (RFC 6455 extension or parameter
   name/value) may carry. */
static int is_tchar(char c) {
  if ((c >= '0' && c <= '9') ||
      (c >= 'A' && c <= 'Z') ||
      (c >= 'a' && c <= 'z'))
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

static size_t skip_ows(const char *buf, size_t i,
                       size_t hi) {
  while (i < hi && is_ows(buf[i])) i++;
  return i;
}

/* Consume one token at *at; 1 if a token was
   there (and *at moved past it), else 0. */
static int take_token(const char *buf, size_t *at,
                      size_t hi) {
  size_t start = *at;
  while (*at < hi && is_tchar(buf[*at])) (*at)++;
  return *at > start;
}

/* Consume one quoted-string at *at (RFC 9110
   5.6.4: qdtext / quoted-pair, closing quote
   required); 1 on success, else 0. */
static int take_quoted(const char *buf, size_t *at,
                       size_t hi) {
  size_t i = *at;
  if (i >= hi || buf[i] != '"') return 0;
  for (i++; i < hi; i++) {
    unsigned char c = (unsigned char)buf[i];
    if (c == '"') { *at = i + 1; return 1; }
    if (c == '\\') {
      if (++i >= hi) return 0;
      c = (unsigned char)buf[i];
      if (!(c == '\t' || c == ' ' ||
            (c >= 0x21 && c <= 0x7e) || c >= 0x80))
        return 0;
    } else if (!(c == '\t' || c == ' ' || c == 0x21 ||
                 (c >= 0x23 && c <= 0x5b) ||
                 (c >= 0x5d && c <= 0x7e) || c >= 0x80))
      return 0;
  }
  return 0;
}

/* 1 if the value buf[lo..hi) is one valid
   extension list (RFC 6455 4.1): a "#" list
   of extensions, each a token with optional
   ";" parameter [ "=" token / quoted-string ]
   parts, empty elements tolerated, at least
   one extension named. Anything else (empty,
   a quoted name, an inner space, a slash, a
   nameless parameter, any non-tchar byte)
   names no readable extension. */
static int valid_list(const char *buf,
                      size_t lo, size_t hi) {
  size_t i = lo;
  int named = 0;
  for (;;) {
    i = skip_ows(buf, i, hi);
    if (take_token(buf, &i, hi)) {
      named = 1;
      for (;;) {
        i = skip_ows(buf, i, hi);
        if (i >= hi || buf[i] != ';') break;
        i = skip_ows(buf, i + 1, hi);
        if (!take_token(buf, &i, hi)) return 0;
        i = skip_ows(buf, i, hi);
        if (i < hi && buf[i] == '=') {
          i = skip_ows(buf, i + 1, hi);
          if (!take_token(buf, &i, hi) &&
              !take_quoted(buf, &i, hi))
            return 0;
        }
      }
      i = skip_ows(buf, i, hi);
    }
    if (i == hi) return named;
    if (buf[i] != ',') return 0;
    i++;
  }
}

int tc_api_sec_websocket_extensions_bad_api37(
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
        colon - line == 24 &&
        bytes_ieq(buf, line,
                  "sec-websocket-extensions", 24) &&
        valid_list(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
