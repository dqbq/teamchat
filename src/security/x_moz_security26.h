/* x_moz_security26: refuse a legacy
   speculative browser POST by its X-Moz
   field at the HTTP boundary (security-26).
   Pure logic, no I/O, no allocation,
   mirroring purpose_security25.

   Why: security-24/25 judge the modern
   Sec-Purpose and legacy Purpose speculative
   claims, but Firefox announced its link
   prefetch drive with a distinct field,
   X-Moz: prefetch, instead, and an
   intermediary may strip the Fetch Metadata /
   Sec-Purpose / Purpose fields while leaving
   X-Moz behind.
   X-Moz is never attached to an ordinary
   fetch() and never to a form POST, and no
   legal client of this fetch-only,
   state-changing POST sends it, so an X-Moz
   field surviving here proves a speculative
   or forged drive; any other value -- empty,
   a list, an unknown token -- is forged
   outright.

   The only legal shape: no X-Moz field
   at all (curl, the CLI, non-browser agents
   and the PAGE fetch() send none, so owner
   and engineer tooling is untouched). Any
   field, "prefetch" included, duplicate or
   not, is refused. Purpose and Sec-Purpose
   are different fields: they stay
   security-25's and security-24's, and are
   not judged here.

   Header block only: the blank line ends it
   and the body is never scanned, so a
   "X-Moz:" line inside a posted body
   is inert. Wired only on POST /api/post;
   reads keep their existing contract (a
   browser prefetching the page legitimately
   sends it there). Forged-claim refusal
   only -- a direct non-browser client sends
   no field and can still claim any
   unreserved name, so exact-name "you"
   impersonation remains token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_X_MOZ_SECURITY26_H
#define TC_SECURITY_X_MOZ_SECURITY26_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries
   any X-Moz field at all: a legacy browser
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
int tc_security26_x_moz_bad(const char *buf,
                              size_t len);

#endif
