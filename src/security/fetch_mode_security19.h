/* fetch_mode_security19: refuse a browser-driven
   POST by its Fetch Metadata mode at the HTTP
   boundary (security-19). Pure logic, no I/O, no
   allocation, mirroring fetch_site_security18.

   Why: origin_guard and fetch_site_security18 judge
   WHERE a browser POST was driven from (Origin,
   Sec-Fetch-Site), but an intermediary can strip
   either while the browser still attaches
   Sec-Fetch-Mode, a forbidden header page script
   and forms cannot set or forge. That field is the
   browser's own verdict on HOW the request was
   driven: a form POST -- the classic drive-by shape
   against this CORS-simple endpoint -- is
   "navigate", a fire-and-forget fetch is "no-cors",
   and a socket upgrade is "websocket". The only
   browser POST this server legitimately serves is
   its own PAGE fetch(), which is "cors" (or
   "same-origin" if ever pinned so).

   The only legal shapes: no Sec-Fetch-Mode field
   at all (curl, the CLI and non-browser agents send
   none, so owner and engineer tooling is untouched),
   or exactly one field whose value is "cors" or
   "same-origin". An empty value, a duplicate field,
   a list or parameterised value, "navigate",
   "no-cors", "websocket", or any other token is
   refused.

   Scope is the header block only: the blank line
   ends it and the body is never scanned, so a
   "Sec-Fetch-Mode:" line inside a posted body is
   inert. Wired only on POST /api/post; reads keep
   their existing contract. Cross-site-drive refusal
   only -- a direct non-browser client sends no
   field and can still claim any unreserved name, so
   exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_FETCH_MODE_SECURITY19_H
#define TC_SECURITY_FETCH_MODE_SECURITY19_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries a
   Sec-Fetch-Mode field this server must refuse on
   POST: empty, duplicate, malformed, "navigate",
   "no-cors", "websocket" or unknown. Absent, or
   exactly one "cors"/"same-origin", is 0. len is
   the whole received request, need not be
   NUL-terminated; the header block end is located
   by byte scan (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the whole buffer
   is treated as header block. NULL with len>0 is
   bad (unverifiable); NULL/empty is 0
   (request_line refuses an empty read first). */
int tc_security19_fetch_mode_bad(const char *buf, size_t len);

#endif
