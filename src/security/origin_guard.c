/* origin_guard implementation: see origin_guard.h. */
#include "origin_guard.h"

/* End of the header block: just past the first CRLFCRLF or
   LFLF terminator, whichever ends first; len if neither. */
static size_t header_block_end(const char *buf, size_t len) {
  size_t i;
  for (i = 0; i < len; i++) {
    if (buf[i] == '\n' && i + 1 < len && buf[i + 1] == '\n')
      return i + 2;
    if (buf[i] == '\r' && i + 3 < len && buf[i + 1] == '\n' &&
        buf[i + 2] == '\r' && buf[i + 3] == '\n')
      return i + 4;
  }
  return len;
}

static int ascii_lower(int c) {
  return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

/* 1 if buf[at..at+n) equals want ignoring ASCII case. The
   caller has already checked the length is exactly n, so
   a longer token never matches by prefix. */
static int bytes_ieq(const char *buf, size_t at, const char *want,
                     size_t n) {
  size_t i;
  for (i = 0; i < n; i++)
    if (ascii_lower((unsigned char)buf[at + i]) != want[i])
      return 0;
  return 1;
}

/* Trim surrounding SP/HTAB from buf[*lo..*hi). */
static void trim_ows(const char *buf, size_t *lo, size_t *hi) {
  while (*lo < *hi && (buf[*lo] == ' ' || buf[*lo] == '\t'))
    (*lo)++;
  while (*hi > *lo &&
         (buf[*hi - 1] == ' ' || buf[*hi - 1] == '\t'))
    (*hi)--;
}

/* Normalise an authority buf[lo..hi) in place by shrinking
   *hi: drop a scheme-default port suffix (":80" when
   is_https is 0, ":443" when 1) and one trailing dot on
   the hostname. Returns 0 if the authority shape is not
   host[:port] / [v6][:port] with a digits-only port. */
static int authority_normalise(const char *buf, size_t lo,
                               size_t *hi, int is_https,
                               size_t *skip) {
  size_t end = *hi, i, port_at = 0, host_end;
  *skip = (size_t)-1;
  if (lo >= end) return 0;
  for (i = lo; i < end; i++) {
    unsigned char c = (unsigned char)buf[i];
    if (c <= 0x20 || c == 0x7f || c == '/' || c == '?' ||
        c == '#' || c == '@' || c == '%' || c == '\\')
      return 0;
  }
  if (buf[lo] == '[') {
    /* Bracketed literal: port, if any, follows the ']'. */
    i = lo + 1;
    while (i < end && buf[i] != ']') i++;
    if (i >= end || i == lo + 1) return 0;
    host_end = i + 1;
    if (host_end < end) {
      if (buf[host_end] != ':') return 0;
      port_at = host_end;
    }
  } else {
    host_end = end;
    for (i = lo; i < end; i++)
      if (buf[i] == ':') { port_at = i; host_end = i; break; }
    if (host_end == lo) return 0;
  }
  if (port_at) {
    size_t plen = end - (port_at + 1);
    if (plen == 0 || plen > 5) return 0;
    for (i = port_at + 1; i < end; i++)
      if (buf[i] < '0' || buf[i] > '9') return 0;
    if ((!is_https && plen == 2 &&
         bytes_ieq(buf, port_at + 1, "80", 2)) ||
        (is_https && plen == 3 &&
         bytes_ieq(buf, port_at + 1, "443", 3)))
      end = port_at; /* default port: same authority */
  }
  /* One trailing dot on a reg-name host names the same
     host; a bracketed literal never carries one. */
  if (buf[lo] != '[' && host_end > lo &&
      buf[host_end - 1] == '.') {
    if (host_end - 1 == lo) return 0;
    *skip = host_end - 1; /* compared around, see below */
  }
  *hi = end;
  return 1;
}

int tc_security_origin_bad(const char *buf, size_t len) {
  size_t end, i;
  size_t o_lo = 0, o_hi = 0, h_lo = 0, h_hi = 0;
  size_t o_skip, h_skip, oi, hi2;
  int origins = 0, hosts = 0, is_https = 0;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  /* Header lines start after the request line. */
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++;
  while (i < end) {
    size_t line = i, colon, vend, v;
    if (buf[i] == '\n') break; /* blank LF line: block over */
    if (buf[i] == '\r' && i + 1 < end && buf[i + 1] == '\n')
      break; /* blank CRLF line: block over */
    colon = i;
    while (colon < end && buf[colon] != '\n' &&
           buf[colon] != ':')
      colon++;
    vend = colon;
    while (vend < end && buf[vend] != '\n') vend++;
    if (vend > line && buf[vend - 1] == '\r') vend--;
    if (colon < end && buf[colon] == ':') {
      v = colon + 1;
      if (colon - line == 6 && bytes_ieq(buf, line, "origin", 6)) {
        origins++;
        o_lo = v; o_hi = vend;
      } else if (colon - line == 4 &&
                 bytes_ieq(buf, line, "host", 4)) {
        hosts++;
        h_lo = v; h_hi = vend;
      }
    }
    i = vend;
    while (i < end && buf[i] != '\n') i++;
    if (i < end) i++; /* next line start */
  }
  if (origins == 0) return 0; /* non-browser client */
  if (origins > 1 || hosts != 1) return 1;
  trim_ows(buf, &o_lo, &o_hi);
  trim_ows(buf, &h_lo, &h_hi);
  /* Serialized origin: scheme "://" authority, nothing
     else. "null", empty, path/query/fragment/userinfo
     and any other scheme all fail here or below. */
  if (o_hi - o_lo > 8 && bytes_ieq(buf, o_lo, "https://", 8)) {
    is_https = 1;
    o_lo += 8;
  } else if (o_hi - o_lo > 7 &&
             bytes_ieq(buf, o_lo, "http://", 7)) {
    o_lo += 7;
  } else {
    return 1;
  }
  if (!authority_normalise(buf, o_lo, &o_hi, is_https, &o_skip))
    return 1;
  if (!authority_normalise(buf, h_lo, &h_hi, is_https, &h_skip))
    return 1;
  oi = o_lo; hi2 = h_lo;
  for (;;) {
    if (oi == o_skip) oi++;
    if (hi2 == h_skip) hi2++;
    if (oi >= o_hi || hi2 >= h_hi) break;
    if (ascii_lower((unsigned char)buf[oi]) !=
        ascii_lower((unsigned char)buf[hi2]))
      return 1;
    oi++; hi2++;
  }
  if (oi == o_skip) oi++;
  if (hi2 == h_skip) hi2++;
  return oi < o_hi || hi2 < h_hi;
}
