/* via_security36: refuse a Via field
   at the HTTP boundary (security-36).
   Pure logic, no I/O, no allocation,
   mirroring proxy_authenticate_
   security35.

   Why: Via is the proxy-chain field
   (RFC 9110 7.6.3): each intermediary
   that forwards a message appends its
   own protocol/version and pseudonym,
   so a Via in a request asserts the
   request already passed named hops.
   This origin sits behind no such
   chain for its fetch-only POST, and
   no legal client sends Via itself:
   browsers never add it, curl and the
   CLI add it only when acting as a
   proxy, and owner proof here is the
   owner-token form field. One arriving
   here means a client is forging a
   proxy chain -- probing whether this
   handler, or a layer in front, trusts
   a claimed intermediary hop -- or a
   layer merged proxy state into an
   origin request. Silently accepting
   would land a post under a forged
   hop claim and teach clients the
   field is safe to send here.

   The only legal shape: no Via field
   at all. Any field -- with a chain,
   empty, duplicate, or junk -- is
   refused. Proxy-Connection,
   Proxy-Authorization and
   Proxy-Authenticate themselves are
   not judged here (security-30/32/35
   own them).

   Header block only: the blank line
   ends it and the body is never
   scanned, so a "Via:" line inside a
   posted body is inert. Wired only on
   POST /api/post; reads keep their
   existing contract. Forged-claim
   refusal only -- a direct non-browser
   client sends no field and can still
   claim any unreserved name, so
   exact-name "you" impersonation
   remains token-dependent and unsolved
   here. */
#ifndef TC_SECURITY_VIA_SECURITY36_H
#define TC_SECURITY_VIA_SECURITY36_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any Via field at all,
   whatever its value, duplicates too.
   Absent is 0. len is the whole
   received request, need not be
   NUL-terminated; the header block
   end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the
   whole buffer is treated as header
   block. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0
   (request_line refuses an empty read
   first). */
int tc_security36_via_bad(
    const char *buf, size_t len);

#endif
