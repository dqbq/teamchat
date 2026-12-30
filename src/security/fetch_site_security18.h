/* fetch_site_security18: refuse a browser-driven
   cross-site POST by its Fetch Metadata at the HTTP
   boundary (security-18). Pure logic, no I/O, no
   allocation, mirroring origin_guard beside it.

   Why: origin_guard (security-10) judges the Origin
   field, but a request can reach this server with no
   Origin to judge -- a privacy tool or intermediary
   strips it, or the driving context never sends one --
   while the browser still attaches Sec-Fetch-Site,
   a forbidden header page script and forms cannot
   set or forge. That field is the browser's own
   verdict on where the request was driven from:
   "cross-site" is proof another site drove it, and
   "same-site" is a sibling subdomain, which is not
   this PAGE either. The only browser POST this
   server legitimately serves is its own PAGE fetch,
   which is "same-origin"; "none" is a browser-
   initiated request with no driving site.

   The only legal shapes: no Sec-Fetch-Site field at
   all (curl, the CLI and non-browser agents send
   none, so owner and engineer tooling is untouched),
   or exactly one field whose value is "same-origin"
   or "none". An empty value, a duplicate field, a
   list or parameterised value, "same-site",
   "cross-site", or any other token is refused.

   Scope is the header block only: the blank line
   ends it and the body is never scanned, so a
   "Sec-Fetch-Site:" line inside a posted body is
   inert. Wired only on POST /api/post; reads keep
   their existing contract. Cross-site-drive refusal
   only -- a direct non-browser client sends no
   field and can still claim any unreserved name, so
   exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_FETCH_SITE_SECURITY18_H
#define TC_SECURITY_FETCH_SITE_SECURITY18_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries a
   Sec-Fetch-Site field this server must refuse on
   POST: empty, duplicate, malformed, "same-site",
   "cross-site" or unknown. Absent, or exactly one
   "same-origin"/"none", is 0. len is the whole
   received request, need not be NUL-terminated; the
   header block end is located by byte scan (CRLFCRLF
   or LFLF, whichever ends first), and with no
   terminator the whole buffer is treated as header
   block. NULL with len>0 is bad (unverifiable);
   NULL/empty is 0 (request_line refuses an empty
   read first). */
int tc_security18_fetch_site_bad(const char *buf, size_t len);

#endif
