/* content_md5_api46
   implementation: see
   content_md5_api46.h. */
#include "content_md5_api46.h"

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

/* Plain base64 alphabet (RFC 4648 4): letters,
   digits, '+' and '/'. '-' and '_' are the
   base64url spellings; neither is this shape. */
static int is_b64(char c) {
  return (c >= 'A' && c <= 'Z') ||
         (c >= 'a' && c <= 'z') ||
         (c >= '0' && c <= '9') ||
         c == '+' || c == '/';
}

/* 1 if the value buf[lo..hi) is exactly one
   valid Content-MD5 digest (RFC 1864): the
   base64 encoding of a 128-bit MD5 is 22
   base64 characters plus "==" padding, 24
   characters in all. Any other length, a
   missing or single pad, or a character
   outside the alphabet names no readable
   digest. */
static int declares_md5(const char *buf,
                        size_t lo, size_t hi) {
  size_t i;
  while (lo < hi && is_ows(buf[lo])) lo++;
  while (hi > lo && is_ows(buf[hi - 1])) hi--;
  if (hi - lo != 24) return 0;
  if (buf[hi - 2] != '=' || buf[hi - 1] != '=')
    return 0;
  for (i = lo; i + 2 < hi; i++)
    if (!is_b64(buf[i])) return 0;
  return 1;
}

int tc_api_content_md5_bad_api46(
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
                  "content-md5", 11) &&
        declares_md5(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
