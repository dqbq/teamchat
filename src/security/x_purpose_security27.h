/* x_purpose_security27: refuse a legacy
   speculative browser POST by its X-Purpose
   field at the HTTP boundary (security-27).
   Pure logic, no I/O, no allocation,
   mirroring x_moz_security26.

   Why: security-24/25/26 judge the modern
   Sec-Purpose, legacy Purpose and Firefox
   X-Moz speculative claims, but old Chrome
   announced its prefetch/preview drive with
   a distinct field, X-Purpose: prefetch (or
   preview), instead, and an intermediary may
   strip the Fetch Metadata / Sec-Purpose /
   Purpose / X-Moz fields while leaving
   X-Purpose behind; purpose_security25
   explicitly leaves it unjudged.
   X-Purpose is never attached to an ordinary
   fetch() and never to a form POST, and no
   legal client of this fetch-only,
   state-changing POST sends it, so an
   X-Purpose field surviving here proves a
   speculative or forged drive; any other
   value -- empty, a list, an unknown token
   -- is forged outright.

   The only legal shape: no X-Purpose field
   at all (curl, the CLI, non-browser agents
   and the PAGE fetch() send none, so owner
   and engineer tooling is untouched). Any
   field, "prefetch"/"preview" included,
   duplicate or not, is refused. Purpose,
   Sec-Purpose and X-Moz are different
   fields: they stay security-25's,
   security-24's and security-26's, and are
   not judged here.

   Header block only: the blank line ends it
   and the body is never scanned, so a
   "X-Purpose:" line inside a posted body
   is inert. Wired only on POST /api/post;
   reads keep their existing contract (a
   browser prefetching the page legitimately
   sends it there). Forged-claim refusal
   only -- a direct non-browser client sends
   no field and can still claim any
   unreserved name, so exact-name "you"
   impersonation remains token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_X_PURPOSE_SECURITY27_H
#define TC_SECURITY_X_PURPOSE_SECURITY27_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries
   any X-Purpose field at all: a legacy browser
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
int tc_security27_x_purpose_bad(const char *buf,
                                  size_t len);

#endif
