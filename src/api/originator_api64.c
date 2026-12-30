/* originator_api64 implementation:
   see originator_api64.h. */
#include "originator_api64.h"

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

static int is_alnum(char c) {
  return (c >= 'a' && c <= 'z') ||
         (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9');
}

/* Local part byte: RFC 5322 atext
   plus the dot separator. */
static int is_local(char c) {
  const char *extra = ".!#$%&'*+-/=?^_`{|}~";
  size_t i;
  if (is_alnum(c)) return 1;
  for (i = 0; extra[i]; i++)
    if (c == extra[i]) return 1;
  return 0;
}

/* Judge one field value buf[lo..hi):
   1 if it is exactly one mailto
   calendar user address
   (mailto:local@domain, scheme
   either case, one @, dotted
   domain labels), 0 if empty or
   not exactly one such address. */
static int declares_address(const char *buf,
                            size_t lo, size_t hi) {
  size_t i = lo, dots = 0;
  while (i < hi && is_ows(buf[i])) i++;
  while (hi > i && is_ows(buf[hi - 1])) hi--;
  if (hi - i < 10) return 0;
  if (!bytes_ieq(buf, i, "mailto:", 7)) return 0;
  i += 7;
  if (i >= hi || !is_local(buf[i]) || buf[i] == '.')
    return 0;
  while (i < hi && buf[i] != '@') {
    if (!is_local(buf[i])) return 0;
    if (buf[i] == '.' && i + 1 < hi &&
        buf[i + 1] == '.')
      return 0;
    i++;
  }
  if (i >= hi || buf[i - 1] == '.') return 0;
  i++;
  if (i >= hi || !is_alnum(buf[i])) return 0;
  for (; i < hi; i++) {
    if (buf[i] == '.') {
      if (buf[i - 1] == '.' || buf[i - 1] == '-')
        return 0;
      dots++;
    } else if (buf[i] == '-') {
      if (buf[i - 1] == '.') return 0;
    } else if (!is_alnum(buf[i])) {
      return 0;
    }
  }
  return dots >= 1 && buf[hi - 1] != '.' &&
         buf[hi - 1] != '-';
}

int tc_api_originator_bad_api64(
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
        bytes_ieq(buf, line, "originator", 10) &&
        declares_address(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
