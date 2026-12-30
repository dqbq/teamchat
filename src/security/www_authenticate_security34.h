/* www_authenticate_security34: refuse a
   WWW-Authenticate field at the HTTP
   boundary (security-34). Pure logic, no
   I/O, no allocation, mirroring
   set_cookie_security33.

   Why: WWW-Authenticate is a response-only
   challenge field (RFC 9110 11.6.1): a
   server sends it with 401 to name the
   auth scheme and realm, and a client
   answers with Authorization, never with
   WWW-Authenticate. One arriving in a
   request means a client is probing
   whether this handler, or a layer in
   front, confuses a server challenge with
   client credentials -- presenting its
   own realm/scheme as if the origin had
   issued it -- or a layer confused
   response state with request state. This
   origin issues no 401 challenge and
   ignores the field, so silently
   accepting would both land a post under
   a forged-challenge attempt and teach
   clients the field is safe to send here.
   No legal client of this fetch-only POST
   sends it: browsers never add it to
   requests, curl and the CLI send
   Authorization at most, proxies do not
   add it to requests, and owner proof
   here is the owner-token form field,
   never a challenge response.

   The only legal shape: no
   WWW-Authenticate field at all. Any
   field -- with parameters, empty,
   duplicate, or junk -- is refused.
   Authorization itself is not judged
   here.

   Header block only: the blank line ends
   it and the body is never scanned, so a
   "WWW-Authenticate:" line inside a
   posted body is inert. Wired only on
   POST /api/post; reads keep their
   existing contract. Forged-claim
   refusal only -- a direct non-browser
   client sends no field and can still
   claim any unreserved name, so
   exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_WWW_AUTHENTICATE_SECURITY34_H
#define TC_SECURITY_WWW_AUTHENTICATE_SECURITY34_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any WWW-Authenticate field at
   all, whatever its value, duplicates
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
int tc_security34_www_authenticate_bad(
    const char *buf, size_t len);

#endif
