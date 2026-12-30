/* want_content_digest_api33
   implementation: see
   want_content_digest_api33.h. */
#include "want_content_digest_api33.h"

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

/* Structured Fields key (RFC 8941 3.1.2):
   first a lower-case letter or '*', then
   lower-case letters, digits, '_', '-',
   '.' or '*'. Algorithm keys such as
   "sha-256" fit; "SHA-256" does not. */
static int is_key_start(char c) {
  return (c >= 'a' && c <= 'z') || c == '*';
}

static int is_key_char(char c) {
  return is_key_start(c) ||
         (c >= '0' && c <= '9') ||
         c == '_' || c == '-' || c == '.';
}

/* 1 if buf[lo..hi) is one member:
   key "=" preference, the preference an
   unsigned decimal integer 0..10
   (RFC 9530). Sets *positive when the
   preference is above 0. No sign, no
   fraction, no parameter, no inner
   space: those are not this shape. */
static int valid_member(const char *buf,
                        size_t lo, size_t hi,
                        int *positive) {
  size_t i = lo;
  int value = 0, digits = 0;
  if (i >= hi || !is_key_start(buf[i])) return 0;
  while (i < hi && is_key_char(buf[i])) i++;
  if (i >= hi || buf[i] != '=') return 0;
  i++; /* past '=' */
  if (i >= hi) return 0;
  for (; i < hi; i++) {
    if (buf[i] < '0' || buf[i] > '9') return 0;
    digits++;
    value = value * 10 + (buf[i] - '0');
    if (value > 10) return 0; /* over range */
  }
  if (digits == 0) return 0;
  *positive = value > 0;
  return 1;
}

/* 1 if the value buf[lo..hi) is exactly
   one valid preference dictionary
   holding at least one positive
   preference. Every member must be
   valid -- an empty member (",,") is
   not tolerated here, unlike the "#"
   list rule -- and an all-zero
   dictionary wants no digest, so it
   is 0. */
static int wants_digest(const char *buf,
                        size_t lo, size_t hi) {
  size_t i = lo;
  int members = 0, positive = 0;
  for (;;) {
    size_t elo = i, ehi;
    int member_positive = 0;
    while (i < hi && buf[i] != ',') i++;
    ehi = i;
    while (elo < ehi && is_ows(buf[elo])) elo++;
    while (ehi > elo && is_ows(buf[ehi - 1])) ehi--;
    if (elo >= ehi) return 0; /* empty member */
    if (!valid_member(buf, elo, ehi,
                      &member_positive))
      return 0;
    members++;
    if (member_positive) positive = 1;
    if (i >= hi) break;
    i++; /* past the comma */
  }
  return members > 0 && positive;
}

int tc_api_want_content_digest_bad_api33(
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
        colon - line == 19 &&
        bytes_ieq(buf, line,
                  "want-content-digest", 19) &&
        wants_digest(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
