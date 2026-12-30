/* header_name_token implementation: see header_name_token.h. */
#include "header_name_token.h"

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

/* RFC 9110 tchar: the only bytes a field name may carry. */
static int is_tchar(unsigned char c) {
  if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
      (c >= '0' && c <= '9'))
    return 1;
  switch (c) {
    case '!': case '#': case '$': case '%': case '&':
    case '\'': case '*': case '+': case '-': case '.':
    case '^': case '_': case '`': case '|': case '~':
      return 1;
    default:
      return 0;
  }
}

int tc_security_header_name_token_bad(const char *buf, size_t len) {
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
     ends the block). The name is the bytes before the first
     colon; it must be one or more tchar. A line with no colon
     has no name here -- header_field_line refuses it. */
  while (i < end) {
    size_t line = i, colon;
    if (buf[i] == '\n') break; /* blank LF line: block over */
    if (buf[i] == '\r' && i + 1 < end && buf[i + 1] == '\n')
      break; /* blank CRLF line: block over */
    colon = i;
    while (colon < end && buf[colon] != '\n' &&
           buf[colon] != ':')
      colon++;
    if (colon < end && buf[colon] == ':') {
      size_t j;
      if (colon == line) return 1; /* empty field name */
      for (j = line; j < colon; j++)
        if (!is_tchar((unsigned char)buf[j])) return 1;
    }
    while (i < end && buf[i] != '\n') i++;
    if (i < end) i++; /* next line start */
  }
  return 0;
}
