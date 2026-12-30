/* fetch_user_security21: refuse a browser-driven
   POST by its Fetch Metadata user-activation
   field at the HTTP boundary (security-21). Pure
   logic, no I/O, no allocation, mirroring
   fetch_dest_security20.

   Why: origin_guard and fetch_site/mode/dest
   (security-18/19/20) judge WHERE a browser POST
   was driven from, HOW and as WHAT, but none
   judges the activation claim. Sec-Fetch-User is
   a forbidden header page script and forms cannot
   set or forge, and the only value a browser ever
   sends for it is the structured-field boolean
   "?1", attached only to a user-activated
   navigation. A POST carrying any other value --
   "?0", "1", "true", an empty value, a list or a
   parameterised value -- is not a shape a browser
   generates, so it is a forged or mangled claim
   and is refused rather than trusted or ignored.

   The only legal shapes: no Sec-Fetch-User field
   at all (curl, the CLI, non-browser agents and
   the PAGE fetch() send none, so owner and
   engineer tooling is untouched), or exactly one
   field whose value is "?1". A duplicate field,
   even of "?1", is refused.

   Scope is the header block only: the blank line
   ends it and the body is never scanned, so a
   "Sec-Fetch-User:" line inside a posted body is
   inert. Wired only on POST /api/post; reads keep
   their existing contract. Forged-claim refusal
   only -- a direct non-browser client sends no
   field and can still claim any unreserved name,
   so exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_FETCH_USER_SECURITY21_H
#define TC_SECURITY_FETCH_USER_SECURITY21_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries a
   Sec-Fetch-User field this server must refuse on
   POST: empty, duplicate, malformed or any value
   other than "?1". Absent, or exactly one "?1",
   is 0. len is the whole received request, need
   not be NUL-terminated; the header block end is
   located by byte scan (CRLFCRLF or LFLF,
   whichever ends first), and with no terminator
   the whole buffer is treated as header block.
   NULL with len>0 is bad (unverifiable);
   NULL/empty is 0 (request_line refuses an empty
   read first). */
int tc_security21_fetch_user_bad(const char *buf, size_t len);

#endif
