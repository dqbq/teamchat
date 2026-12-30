/* host_header implementation: see host_header.h. */
#include "host_header.h"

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

/* 1 if buf[at..at+4) is "host" ignoring ASCII case. The
   caller has already checked the name is exactly 4 bytes,
   so "Hostname" and "X-Host" never match. */
static int name_is_host(const char *buf, size_t at) {
  static const char want[] = "host";
  size_t i;
  for (i = 0; i < 4; i++)
    if (ascii_lower((unsigned char)buf[at + i]) != want[i])
      return 0;
  return 1;
}

int tc_security_host_header_bad(const char *buf, size_t len) {
  size_t end, i, line_end;
  int require_host, hosts = 0;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  /* The version token ends the request line: exactly
     " HTTP/1.1" requires Host, exactly " HTTP/1.0" merely
     permits it. Anything else is request_line's verdict,
     not this guard's. */
  line_end = 0;
  while (line_end < end && buf[line_end] != '\n') line_end++;
  if (line_end > 0 && buf[line_end - 1] == '\r') line_end--;
  if (line_end < 9 || buf[line_end - 9] != ' ' ||
      buf[line_end - 8] != 'H' || buf[line_end - 7] != 'T' ||
      buf[line_end - 6] != 'T' || buf[line_end - 5] != 'P' ||
      buf[line_end - 4] != '/' || buf[line_end - 3] != '1' ||
      buf[line_end - 2] != '.')
    return 0;
  if (buf[line_end - 1] == '1')
    require_host = 1;
  else if (buf[line_end - 1] == '0')
    require_host = 0;
  else
    return 0;
  /* Header lines start after the request line. */
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++;
  while (i < end) {
    size_t line = i, colon, vend;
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
    if (colon < end && buf[colon] == ':' &&
        colon - line == 4 && name_is_host(buf, line)) {
      size_t v = colon + 1, j;
      hosts++;
      /* Trim surrounding SP/HTAB; what remains must be a
         non-empty authority with no whitespace inside. */
      while (v < vend && (buf[v] == ' ' || buf[v] == '\t')) v++;
      while (vend > v &&
             (buf[vend - 1] == ' ' || buf[vend - 1] == '\t'))
        vend--;
      if (v == vend) return 1; /* empty Host value */
      for (j = v; j < vend; j++)
        if (buf[j] == ' ' || buf[j] == '\t') return 1;
    }
    i = vend;
    while (i < end && buf[i] != '\n') i++;
    if (i < end) i++; /* next line start */
  }
  if (hosts > 1) return 1; /* duplicate, even if identical */
  return require_host && hosts == 0;
}
