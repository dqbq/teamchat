/* transfer_encoding implementation: see transfer_encoding.h. */
#include "transfer_encoding.h"

static int ascii_lower(int c) {
  return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

static int is_pad(int c) {
  return c == ' ' || c == '\t' || c == '\v' || c == '\f';
}

int tc_security_transfer_encoding_present(const char *headers, size_t hlen) {
  static const char name[] = "transfer-encoding";
  const size_t nlen = sizeof name - 1;
  size_t i = 0;
  if (!headers || hlen == 0) return 0;
  /* Skip the request line: only header lines count. */
  while (i < hlen && headers[i] != '\n') i++;
  if (i < hlen) i++;
  while (i < hlen) {
    size_t line = i, end, p, j;
    int match = 1;
    while (i < hlen && headers[i] != '\n') i++;
    end = i; /* line is [line, end), '\r' stripped below */
    if (i < hlen) i++;
    if (end > line && headers[end - 1] == '\r') end--;
    p = line;
    /* Leading pad (obs-fold) does not hide the name. */
    while (p < end && is_pad((unsigned char)headers[p])) p++;
    if (end - p <= nlen) continue;
    for (j = 0; j < nlen; j++) {
      int c = ascii_lower((unsigned char)headers[p + j]);
      /* Underscore where the hyphen belongs is a near-miss
         some parsers normalise into the real header. */
      if (name[j] == '-' && c == '_') continue;
      if (c != name[j]) { match = 0; break; }
    }
    if (!match) continue;
    p += nlen;
    /* Pad before the colon is the other classic near-miss. */
    while (p < end && is_pad((unsigned char)headers[p])) p++;
    if (p < end && headers[p] == ':') return 1;
  }
  return 0;
}
