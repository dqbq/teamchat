/* header_bytes implementation: see header_bytes.h. */
#include "header_bytes.h"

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

int tc_security_header_bytes_bad(const char *buf, size_t len) {
  size_t end, i;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  /* Skip the request line: its bytes are route_guard's
     verdict (404), not this guard's. */
  i = 0;
  while (i < end && buf[i] != '\n') i++;
  if (i < end) i++;
  for (; i < end; i++) {
    unsigned char c = (unsigned char)buf[i];
    if (c == '\t' || c == '\n') continue;
    if (c == '\r') {
      /* CR is a line ending only as CRLF; a bare CR is a
         parser disagreement about where the line ends. */
      if (i + 1 < end && buf[i + 1] == '\n') continue;
      return 1;
    }
    if (c < 0x20 || c == 0x7f) return 1;
  }
  return 0;
}
