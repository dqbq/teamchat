/* header_field_line implementation: see header_field_line.h. */
#include "header_field_line.h"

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

int tc_security_header_field_line_bad(const char *buf, size_t len) {
  size_t end, i;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  /* Skip the request line: it is not a header, and its bytes
     are route_guard's verdict (404), not this guard's. */
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++;
  /* i is now at a header-line start (or at the blank line that
     ends the block). Each non-empty line must carry a colon
     after a non-empty field name; only the first colon of the
     line is the name/value separator. */
  while (i < end) {
    size_t line = i;
    int colon = 0;
    if (buf[i] == '\n') break; /* blank LF line: block over */
    if (buf[i] == '\r' && i + 1 < end && buf[i + 1] == '\n')
      break; /* blank CRLF line: block over */
    while (i < end && buf[i] != '\n') {
      if (buf[i] == ':') colon = 1;
      i++;
    }
    if (!colon) return 1;          /* junk line, not a field */
    if (buf[line] == ':') return 1; /* empty field name */
    if (i < end) i++; /* next line start */
  }
  return 0;
}
