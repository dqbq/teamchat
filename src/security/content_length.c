/* content_length implementation: see content_length.h. */
#include "content_length.h"

static int ascii_lower(int c) {
  return (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
}

long tc_security_content_length(const char *headers, size_t hlen) {
  static const char name[] = "content-length";
  const size_t nlen = sizeof name - 1;
  long found = -1;
  size_t i = 0;
  if (!headers || hlen == 0) return -1;
  /* Skip the request line: only header lines count. */
  while (i < hlen && headers[i] != '\n') i++;
  if (i < hlen) i++;
  while (i < hlen) {
    size_t line = i, end;
    while (i < hlen && headers[i] != '\n') i++;
    end = i; /* line is [line, end), '\r' stripped below */
    if (i < hlen) i++;
    if (end > line && headers[end - 1] == '\r') end--;
    if (end - line <= nlen) continue;
    {
      size_t j;
      int match = 1;
      for (j = 0; j < nlen; j++)
        if (ascii_lower((unsigned char)headers[line + j]) != name[j]) {
          match = 0;
          break;
        }
      if (!match || headers[line + nlen] != ':') continue;
    }
    {
      size_t p = line + nlen + 1;
      long v = 0;
      int digits = 0;
      while (p < end && (headers[p] == ' ' || headers[p] == '\t')) p++;
      while (p < end && headers[p] >= '0' && headers[p] <= '9') {
        if (v <= 1000000L) {
          v = v * 10 + (headers[p] - '0');
          if (v > 1000000L) v = TC_SECURITY_CL_SATURATED;
        }
        digits++;
        p++;
      }
      while (p < end && (headers[p] == ' ' || headers[p] == '\t')) p++;
      if (!digits || p != end) return -2;
      if (found >= 0 && found != v) return -2;
      found = v;
    }
  }
  return found;
}
