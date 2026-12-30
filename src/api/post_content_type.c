/* post_content_type implementation: see
   post_content_type.h. */
#include "post_content_type.h"

/* End of the header block: just past the first CRLFCRLF
   or LFLF terminator, whichever ends first; len if
   neither. */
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

/* 1 if buf[at..at+n) equals want ignoring ASCII case.
   The caller has already checked the length is exactly
   n, so a longer token never matches by prefix. */
static int bytes_ieq(const char *buf, size_t at,
                     const char *want, size_t n) {
  size_t i;
  for (i = 0; i < n; i++)
    if (ascii_lower((unsigned char)buf[at + i]) !=
        want[i])
      return 0;
  return 1;
}

/* RFC 9110 token characters: a charset value carrying
   anything else (quote, semicolon, space) is off-grammar
   here, so no quoted-string form needs misparsing. */
static int is_tchar(unsigned char c) {
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9'))
    return 1;
  switch (c) {
    case '!': case '#': case '$': case '%': case '&':
    case '\'': case '*': case '+': case '-': case '.':
    case '^': case '_': case '`': case '|': case '~':
      return 1;
    default:
      return 0;
  }
}

static size_t skip_ows(const char *buf, size_t i,
                       size_t end) {
  while (i < end && (buf[i] == ' ' || buf[i] == '\t'))
    i++;
  return i;
}

/* 1 if the trimmed value buf[v..vend) is exactly the one
   legal declared form type, with at most one charset
   parameter after it. */
static int value_ok(const char *buf, size_t v,
                    size_t vend) {
  static const char media[] =
      "application/x-www-form-urlencoded";
  size_t n = sizeof media - 1, i;
  if (vend - v < n || !bytes_ieq(buf, v, media, n))
    return 0;
  i = skip_ows(buf, v + n, vend);
  if (i == vend) return 1;
  if (buf[i] != ';') return 0;
  i = skip_ows(buf, i + 1, vend);
  if (vend - i < 7 || !bytes_ieq(buf, i, "charset", 7))
    return 0;
  i = skip_ows(buf, i + 7, vend);
  if (i >= vend || buf[i] != '=') return 0;
  i = skip_ows(buf, i + 1, vend);
  if (i >= vend) return 0; /* empty charset value */
  while (i < vend && is_tchar((unsigned char)buf[i]))
    i++;
  i = skip_ows(buf, i, vend);
  return i == vend; /* no second parameter, no junk */
}

int tc_api_post_content_type_bad(const char *buf,
                                 size_t len) {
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
    size_t line = i, colon, vend, v, next;
    if (buf[i] == '\n') break; /* blank LF line */
    if (buf[i] == '\r' && i + 1 < end &&
        buf[i + 1] == '\n')
      break; /* blank CRLF line */
    colon = i;
    while (colon < end && buf[colon] != '\n' &&
           buf[colon] != ':')
      colon++;
    vend = colon;
    while (vend < end && buf[vend] != '\n') vend++;
    next = vend < end ? vend + 1 : vend;
    if (vend > line && buf[vend - 1] == '\r') vend--;
    if (colon < end && buf[colon] == ':' &&
        colon - line == 12 &&
        bytes_ieq(buf, line, "content-type", 12)) {
      fields++;
      v = skip_ows(buf, colon + 1, vend);
      while (vend > v &&
             (buf[vend - 1] == ' ' ||
              buf[vend - 1] == '\t'))
        vend--;
      if (!value_ok(buf, v, vend)) bad = 1;
    }
    i = next;
  }
  return bad || fields > 1; /* duplicate, even identical */
}
