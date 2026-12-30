/* if_api53 implementation:
   see if_api53.h. */
#include "if_api53.h"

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

/* One bracketed token buf[lo..hi) opening with
   open and closing with close: 1 if a non-empty
   token with no OWS sits inside, else 0. */
static int token_ok(const char *buf, size_t lo,
                    size_t hi, char close) {
  size_t i;
  if (hi <= lo + 1 || buf[hi - 1] != close)
    return 0;
  for (i = lo + 1; i + 1 < hi; i++)
    if (is_ows(buf[i]) || buf[i] == buf[lo])
      return 0;
  return 1;
}

/* Judge one parenthesised list buf[lo..hi):
   1 if it holds a readable <token> or [etag]
   condition (a leading Not is just text here). */
static int list_is_condition(const char *buf,
                             size_t lo, size_t hi) {
  size_t i;
  for (i = lo; i < hi; i++) {
    char close = buf[i] == '<' ? '>' :
                 buf[i] == '[' ? ']' : 0;
    size_t j;
    if (!close) continue;
    for (j = i + 1; j < hi && buf[j] != close; j++)
      ;
    if (j < hi && token_ok(buf, i, j + 1, close))
      return 1;
    i = j;
  }
  return 0;
}

/* Judge one field value buf[lo..hi): a sequence
   of optional <resource> tags and condition
   lists, nothing else; 1 if at least one list
   is readable. */
static int declares_if(const char *buf,
                       size_t lo, size_t hi) {
  size_t i = lo;
  int lists = 0;
  while (i < hi) {
    while (i < hi && is_ows(buf[i])) i++;
    if (i >= hi) break;
    if (buf[i] == '<') {
      size_t j = i + 1;
      while (j < hi && buf[j] != '>') j++;
      if (j >= hi || !token_ok(buf, i, j + 1, '>'))
        return 0;
      i = j + 1;
    } else if (buf[i] == '(') {
      size_t j = i + 1;
      while (j < hi && buf[j] != ')') j++;
      if (j >= hi ||
          !list_is_condition(buf, i + 1, j))
        return 0;
      lists++;
      i = j + 1;
    } else {
      return 0;
    }
  }
  return lists > 0;
}

int tc_api_if_bad_api53(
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
        colon - line == 2 &&
        bytes_ieq(buf, line, "if", 2) &&
        declares_if(buf, colon + 1, vend))
      return 1;
    i = next;
  }
  return 0;
}
