/* proxy_authenticate_security35: refuse
   a Proxy-Authenticate field at the HTTP
   boundary (security-35). Pure logic, no
   I/O, no allocation, mirroring
   www_authenticate_security34.

   Why: Proxy-Authenticate is a response-
   only challenge field (RFC 9110 11.7.1):
   a proxy sends it with 407 to name the
   auth scheme and realm, and a client
   answers the proxy with
   Proxy-Authorization, never with
   Proxy-Authenticate, and never to the
   origin. One arriving in a request here
   means a client is probing whether this
   handler, or a layer in front, confuses
   a proxy challenge with origin state --
   presenting its own proxy realm/scheme
   as if a proxy had issued it -- or a
   layer merged proxy response state into
   an origin request. This origin is not
   a proxy, issues no 407 challenge and
   ignores the field, so silently
   accepting would both land a post under
   a forged proxy-challenge attempt and
   teach clients the field is safe to
   send here. No legal client of this
   fetch-only POST sends it: browsers
   never add it to requests, curl and the
   CLI send Proxy-Authorization to a
   proxy at most, and owner proof here is
   the owner-token form field, never a
   proxy challenge response.

   The only legal shape: no
   Proxy-Authenticate field at all. Any
   field -- with parameters, empty,
   duplicate, or junk -- is refused.
   Proxy-Authorization and
   WWW-Authenticate themselves are not
   judged here (security-32/34 own them).

   Header block only: the blank line ends
   it and the body is never scanned, so a
   "Proxy-Authenticate:" line inside a
   posted body is inert. Wired only on
   POST /api/post; reads keep their
   existing contract. Forged-claim
   refusal only -- a direct non-browser
   client sends no field and can still
   claim any unreserved name, so
   exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_PROXY_AUTHENTICATE_SECURITY35_H
#define TC_SECURITY_PROXY_AUTHENTICATE_SECURITY35_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any Proxy-Authenticate field
   at all, whatever its value, duplicates
   too. Absent is 0. len is the whole
   received request, need not be
   NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first), and with
   no terminator the whole buffer is
   treated as header block. NULL with
   len>0 is bad (unverifiable);
   NULL/empty is 0 (request_line refuses
   an empty read first). */
int tc_security35_proxy_authenticate_bad(
    const char *buf, size_t len);

#endif
