/* delta_base_api49
   implementation: see
   delta_base_api49.h. */
#include "delta_base_api49.h"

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

/* RFC 9110 etagc: %x21 / %x23-7E / obs-text.
   Space (%x20) and DQUOTE (%x22) end or break
   the opaque tag, never sit inside it. */
static int is_etagc(unsigned char c) {
  return c == 0x21 || (c >= 0x23 && c <= 0x7e) ||
         c >= 0x80;
}

/* Judge one field value buf[lo..hi): 1 if it is
   exactly one valid entity-tag (RFC 9110 8.8.3,
   the RFC 3229 Delta-Base value), 0 if empty
   or not exactly one valid entity-tag. */
static int declares_base(const char *buf,
                         size_t lo, size_t hi) {
  size_t i = lo;
  while (i < hi && is_ows(buf[i])) i++;
  if (i == hi) return 0;
  /* Optional weak prefix, exact "W/" only. */
  if (i + 1 < hi && buf[i] == 'W' &&
      buf[i + 1] == '/')
    i += 2;
  if (i >= hi || buf[i] != '"') return 0;
  i++;
  while (i < hi && buf[i] != '"') {
    if (!is_etagc((unsigned char)buf[i]))
      return 0;
    i++;
  }
  if (i >= hi) return 0; /* unterminated */
  i++;                   /* past closing quote */
  while (i < hi && is_ows(buf[i])) i++;
  return i == hi;
}

int tc_api_delta_base_bad_api49(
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
                  "delta-base", 10) &&
        declares_base(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
