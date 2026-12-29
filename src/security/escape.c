#include "escape.h"

static const char *entity_for(char c, size_t *len) {
  switch (c) {
    case '&':  *len = 5; return "&amp;";
    case '<':  *len = 4; return "&lt;";
    case '>':  *len = 4; return "&gt;";
    case '"':  *len = 6; return "&quot;";
    case '\'': *len = 5; return "&#39;";
    default:   *len = 1; return NULL;
  }
}

size_t tc_escape_html(char *dst, size_t cap, const char *src) {
  size_t needed = 0; /* full escaped length, excluding NUL */
  size_t used = 0;   /* bytes actually written, excluding NUL */
  int stopped = 0;   /* first unit that did not fit ends output */
  if (!src) src = "";
  for (const char *p = src; *p; p++) {
    size_t elen;
    const char *ent = entity_for(*p, &elen);
    needed += elen;
    if (!stopped && dst && cap > 0 && used + elen >= cap)
      stopped = 1;
    if (!stopped && dst && cap > 0) {
      /* Whole entity (or plain byte) plus NUL fits: write it.
         Once one unit does not fit, later units are skipped
         too -- output stays a clean prefix, never a splice. */
      if (ent) {
        for (size_t i = 0; i < elen; i++) dst[used++] = ent[i];
      } else {
        dst[used++] = *p;
      }
    }
  }
  if (dst && cap > 0) dst[used] = '\0';
  return needed;
}
