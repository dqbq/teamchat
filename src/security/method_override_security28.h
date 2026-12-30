/* method_override_security28: refuse a
   method-override POST by its
   X-HTTP-Method-Override field at the HTTP
   boundary (security-28). Pure logic, no
   I/O, no allocation, mirroring
   x_purpose_security27.

   Why: this server routes on the request
   line's method alone, but the
   X-HTTP-Method-Override field exists so a
   POST can masquerade as another method
   (PUT, DELETE, ...) to frameworks and
   intermediaries that honour it; a client
   attaching it here is either probing for
   such a layer in front of this
   state-changing POST or forging the
   shape outright, and any layer that did
   honour it would judge a different
   request than the one this handler
   serves. No legal client of this
   fetch-only POST sends it: fetch() and
   forms state their real method on the
   request line, and curl, the CLI and
   non-browser agents send no override.

   The only legal shape: no
   X-HTTP-Method-Override field at all.
   Any field -- "PUT"/"DELETE"/"GET", a
   list, empty, an unknown token,
   duplicate or not -- is refused.
   X-Method-Override and X-HTTP-Method are
   different fields and are not judged
   here.

   Header block only: the blank line ends
   it and the body is never scanned, so an
   "X-HTTP-Method-Override:" line inside a
   posted body is inert. Wired only on
   POST /api/post; reads keep their
   existing contract. Forged-claim refusal
   only -- a direct non-browser client
   sends no field and can still claim any
   unreserved name, so exact-name "you"
   impersonation remains token-dependent
   and unsolved here. */
#ifndef TC_SECURITY_METHOD_OVERRIDE_SECURITY28_H
#define TC_SECURITY_METHOD_OVERRIDE_SECURITY28_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any X-HTTP-Method-Override
   field at all: an override claim proves
   a masquerading or forged drive, every
   value is refused, and duplicates too.
   Absent is 0. len is the whole received
   request, need not be NUL-terminated;
   the header block end is located by byte
   scan (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the
   whole buffer is treated as header
   block. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0
   (request_line refuses an empty read
   first). */
int tc_security28_method_override_bad(
    const char *buf, size_t len);

#endif
