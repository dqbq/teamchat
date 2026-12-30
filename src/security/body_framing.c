/* body_framing implementation: see body_framing.h. */
#include "body_framing.h"

/* End of the header block: just past the first CRLFCRLF
   or LFLF terminator, whichever ends first; 0 if neither
   terminator is present (no body boundary to judge). */
static size_t header_block_end(const char *buf, size_t len) {
  size_t i;
  for (i = 0; i < len; i++) {
    if (buf[i] == '\n' && i + 1 < len && buf[i + 1] == '\n')
      return i + 2;
    if (buf[i] == '\r' && i + 3 < len && buf[i + 1] == '\n' &&
        buf[i + 2] == '\r' && buf[i + 3] == '\n')
      return i + 4;
  }
  return 0;
}

int tc_security_body_framing_bad(const char *buf, size_t len,
                                 long content_length) {
  size_t end, received;
  if (!buf) return len > 0;
  if (len == 0) return 0;
  end = header_block_end(buf, len);
  if (end == 0 || end >= len) return 0;
  received = len - end;
  /* No declared length: any received body byte is
     undeclared framing. A declared length bounds the
     body exactly; a shorter received body is the
     incomplete-body verdict's business, not this one. */
  if (content_length < 0) return 1;
  return received > (size_t)content_length;
}
