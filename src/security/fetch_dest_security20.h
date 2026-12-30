/* fetch_dest_security20: refuse a browser-driven
   POST by its Fetch Metadata destination at the
   HTTP boundary (security-20). Pure logic, no I/O,
   no allocation, mirroring fetch_mode_security19.

   Why: origin_guard, fetch_site_security18 and
   fetch_mode_security19 judge WHERE a browser POST
   was driven from and HOW, but an intermediary can
   strip those fields while the browser still
   attaches Sec-Fetch-Dest, a forbidden header page
   script and forms cannot set or forge. That field
   is the browser's own verdict on WHAT it thinks
   it is loading: a form drive-by against this
   CORS-simple endpoint is "document", an embedded
   frame is "iframe"/"frame", a subresource load
   is "image"/"script"/"style"/"font"/"worker"
   and so on. The only browser POST this server
   legitimately serves is its own PAGE fetch(),
   whose destination is "empty".

   The only legal shapes: no Sec-Fetch-Dest field
   at all (curl, the CLI and non-browser agents
   send none, so owner and engineer tooling is
   untouched), or exactly one field whose value is
   "empty". An empty value, a duplicate field, a
   list or parameterised value, "document", any
   subresource destination, or any other token is
   refused.

   Scope is the header block only: the blank line
   ends it and the body is never scanned, so a
   "Sec-Fetch-Dest:" line inside a posted body is
   inert. Wired only on POST /api/post; reads keep
   their existing contract. Cross-site-drive
   refusal only -- a direct non-browser client
   sends no field and can still claim any
   unreserved name, so exact-name "you"
   impersonation remains token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_FETCH_DEST_SECURITY20_H
#define TC_SECURITY_FETCH_DEST_SECURITY20_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries a
   Sec-Fetch-Dest field this server must refuse on
   POST: empty, duplicate, malformed, "document",
   a subresource destination or unknown. Absent,
   or exactly one "empty", is 0. len is the whole
   received request, need not be NUL-terminated;
   the header block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends first), and
   with no terminator the whole buffer is treated
   as header block. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0 (request_line
   refuses an empty read first). */
int tc_security20_fetch_dest_bad(const char *buf, size_t len);

#endif
