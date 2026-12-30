/* sec_purpose_security24: refuse a
   speculative browser POST by its Sec-Purpose
   field at the HTTP boundary (security-24).
   Pure logic, no I/O, no allocation,
   mirroring upgrade_insecure_requests_
   security23.

   Why: origin_guard and fetch_site/mode/dest/
   user plus upgrade-insecure-requests
   (security-18..23) judge where, how, as
   what, with what activation and with what
   upgrade claim a browser POST was driven,
   but none judges the speculative claim.
   Sec-Purpose is a forbidden header page
   script and forms cannot set or forge, and
   a browser attaches it only to a speculative
   prefetch/prerender fetch (values such as
   "prefetch" or "prefetch;prerender") --
   never to an ordinary fetch() and never to
   a form POST. This POST endpoint is
   fetch-only and state-changing, so a
   Sec-Purpose surviving here (Fetch Metadata
   stripped by an intermediary) proves a
   speculative or forged drive; any other
   value -- empty, a list, an unknown token --
   is forged outright.

   The only legal shape: no Sec-Purpose field
   at all (curl, the CLI, non-browser agents
   and the PAGE fetch() send none, so owner
   and engineer tooling is untouched). Any
   field, "prefetch" included, duplicate or
   not, is refused.

   Header block only: the blank line ends it
   and the body is never scanned, so a
   "Sec-Purpose:" line inside a posted body
   is inert. Wired only on POST /api/post;
   reads keep their existing contract (a
   browser prefetching the page legitimately
   sends it there). Forged-claim refusal
   only -- a direct non-browser client sends
   no field and can still claim any
   unreserved name, so exact-name "you"
   impersonation remains token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_SEC_PURPOSE_SECURITY24_H
#define TC_SECURITY_SEC_PURPOSE_SECURITY24_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries
   any Sec-Purpose field at all: a browser
   value proves a speculative fetch, every
   other value is forged, and duplicates too.
   Absent is 0. len is the whole received
   request, need not be NUL-terminated; the
   header block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends first),
   and with no terminator the whole buffer is
   treated as header block. NULL with len>0
   is bad (unverifiable); NULL/empty is 0
   (request_line refuses an empty read
   first). */
int tc_security24_sec_purpose_bad(const char *buf,
                                  size_t len);

#endif
