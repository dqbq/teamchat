/* accept_api19 implementation: see accept_api19.h. */
#include "accept_api19.h"
#include <string.h>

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

/* RFC 9110 token characters. */
static int is_tchar(char c) {
  if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
      (c >= '0' && c <= '9'))
    return 1;
  return strchr("!#$%&'*+-.^_`|~", c) != NULL;
}

/* 1 if buf[at..at+n) equals want[0..n) ignoring
   ASCII case; caller checked the lengths match. */
static int bytes_ieq(const char *buf, size_t at,
                     const char *want, size_t n) {
  size_t i;
  for (i = 0; i < n; i++)
    if (ascii_lower((unsigned char)buf[at + i]) !=
        ascii_lower((unsigned char)want[i]))
      return 0;
  return 1;
}

/* Trim OWS off buf[*lo..*hi). */
static void trim(const char *buf, size_t *lo, size_t *hi) {
  while (*lo < *hi && is_ows(buf[*lo])) (*lo)++;
  while (*hi > *lo && is_ows(buf[*hi - 1])) (*hi)--;
}

/* One media-range part (type or subtype): a token,
   or the single "*". */
static int part_ok(const char *buf, size_t lo, size_t hi) {
  size_t i;
  if (lo >= hi) return 0;
  if (hi - lo == 1 && buf[lo] == '*') return 1;
  for (i = lo; i < hi; i++)
    if (!is_tchar(buf[i]) || buf[i] == '*') return 0;
  return 1;
}

/* qvalue in milli-units 0..1000, or -1 malformed:
   "0"/"1" with an optional fraction of up to
   three digits, all zero after "1" (RFC 9110
   12.4.2). */
static int parse_q(const char *buf, size_t lo, size_t hi) {
  size_t i;
  int milli, scale = 100;
  if (lo >= hi || (buf[lo] != '0' && buf[lo] != '1'))
    return -1;
  milli = (buf[lo] - '0') * 1000;
  if (lo + 1 == hi) return milli;
  if (buf[lo + 1] != '.' || lo + 2 >= hi ||
      hi - lo > 5)
    return -1;
  for (i = lo + 2; i < hi; i++) {
    if (buf[i] < '0' || buf[i] > '9') return -1;
    if (milli == 1000 && buf[i] != '0') return -1;
    milli += (buf[i] - '0') * scale;
    scale /= 10;
  }
  return milli;
}

/* Judge one list entry buf[lo..hi) against the
   offered type/subtype. Returns -1 malformed,
   else the match specificity 0..2 with *q set,
   or 3 for a well-formed non-match. */
static int entry_spec(const char *buf, size_t lo,
                      size_t hi, const char *otype,
                      size_t olen, const char *osub,
                      size_t slen, int *q) {
  size_t semi = lo, slash, tlo, thi, slo, shi, p;
  int seen_q = 0;
  *q = 1000;
  while (semi < hi && buf[semi] != ';') semi++;
  tlo = lo; thi = semi; trim(buf, &tlo, &thi);
  slash = tlo;
  while (slash < thi && buf[slash] != '/') slash++;
  if (slash >= thi) return -1;
  slo = slash + 1; shi = thi;
  thi = slash; trim(buf, &tlo, &thi);
  trim(buf, &slo, &shi);
  if (!part_ok(buf, tlo, thi) ||
      !part_ok(buf, slo, shi))
    return -1;
  if (thi - tlo == 1 && buf[tlo] == '*' &&
      !(shi - slo == 1 && buf[slo] == '*'))
    return -1; /* */plain is not a media range */
  p = semi;
  while (p < hi) {
    size_t eq, plo, phi, vlo, vhi, i;
    p++; /* past ';' */
    plo = p;
    while (p < hi && buf[p] != ';') p++;
    phi = p; trim(buf, &plo, &phi);
    eq = plo;
    while (eq < phi && buf[eq] != '=') eq++;
    if (eq >= phi) return -1;
    vlo = eq + 1; vhi = phi; phi = eq;
    trim(buf, &plo, &phi); trim(buf, &vlo, &vhi);
    if (plo >= phi || vlo >= vhi) return -1;
    for (i = plo; i < phi; i++)
      if (!is_tchar(buf[i])) return -1;
    for (i = vlo; i < vhi; i++)
      if (!is_tchar(buf[i])) return -1;
    if (phi - plo == 1 &&
        ascii_lower((unsigned char)buf[plo]) == 'q') {
      if (seen_q) return -1;
      seen_q = 1;
      *q = parse_q(buf, vlo, vhi);
      if (*q < 0) return -1;
    }
  }
  if (thi - tlo == 1 && buf[tlo] == '*') return 0;
  if (thi - tlo != olen ||
      !bytes_ieq(buf, tlo, otype, olen))
    return 3;
  if (shi - slo == 1 && buf[slo] == '*') return 1;
  if (shi - slo == slen &&
      bytes_ieq(buf, slo, osub, slen))
    return 2;
  return 3;
}

int tc_api_accept_bad_api19(const char *buf,
                            size_t len,
                            const char *offered) {
  size_t end, i, olen, slen;
  const char *oslash;
  int fields = 0, best_spec = -1, best_q = 0;
  if (!buf) return len > 0;
  if (!offered) return 1;
  oslash = strchr(offered, '/');
  if (!oslash || oslash == offered ||
      !oslash[1] || strchr(oslash + 1, '/'))
    return 1;
  olen = (size_t)(oslash - offered);
  slen = strlen(oslash + 1);
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++; /* past the request line */
  while (i < end) {
    size_t line = i, colon, vend, next, p;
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
        colon - line == 6 &&
        bytes_ieq(buf, line, "accept", 6)) {
      fields++;
      p = colon + 1;
      for (;;) {
        size_t comma = p, qv_lo = p;
        int q = 1000, spec;
        while (comma < vend && buf[comma] != ',')
          comma++;
        spec = entry_spec(buf, qv_lo, comma, offered,
                          olen, oslash + 1, slen, &q);
        if (spec < 0) return 1; /* malformed entry */
        if (spec <= 2) {
          if (spec > best_spec) {
            best_spec = spec; best_q = q;
          } else if (spec == best_spec && q > best_q)
            best_q = q;
        }
        if (comma >= vend) break;
        p = comma + 1;
        if (p >= vend) return 1; /* trailing comma */
      }
    }
    i = next;
  }
  if (!fields) return 0;
  return best_spec < 0 || best_q == 0;
}
