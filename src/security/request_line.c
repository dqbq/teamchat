/* request_line implementation: see request_line.h. */
#include "request_line.h"

/* The version token is exactly "HTTP/1.0" or "HTTP/1.1":
   eight bytes, differing only in the last one. */
static int version_ok(const char *v, size_t n) {
  static const char want[] = "HTTP/1.";
  size_t i;
  if (n != 8) return 0;
  for (i = 0; i < 7; i++)
    if (v[i] != want[i]) return 0;
  return v[7] == '0' || v[7] == '1';
}

int tc_security_request_line_bad(const char *buf, size_t len) {
  size_t line_end, sp1, sp2;
  if (!buf || len == 0) return 1;
  /* The first line ends at the first LF; no LF, no complete
     request line. One CR immediately before the LF is the
     CRLF ending, not part of the version token. */
  line_end = 0;
  while (line_end < len && buf[line_end] != '\n') line_end++;
  if (line_end == len) return 1;
  if (line_end > 0 && buf[line_end - 1] == '\r') line_end--;
  /* Exactly two SP separators: sp1 ends the method, sp2 ends
     the target, and everything after sp2 must be the version
     token alone -- a fourth token, a doubled SP or a
     trailing SP all make the version check fail, and HTAB
     separators leave fewer than two SPs to find. */
  sp1 = 0;
  while (sp1 < line_end && buf[sp1] != ' ') sp1++;
  if (sp1 == 0 || sp1 >= line_end) return 1; /* empty method */
  sp2 = sp1 + 1;
  while (sp2 < line_end && buf[sp2] != ' ') sp2++;
  if (sp2 >= line_end) return 1; /* no version token */
  if (sp2 == sp1 + 1) return 1;  /* empty target */
  return !version_ok(buf + sp2 + 1, line_end - (sp2 + 1));
}
