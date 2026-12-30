/* set_cookie_security33: refuse a
   Set-Cookie field at the HTTP boundary
   (security-33). Pure logic, no I/O, no
   allocation, mirroring
   proxy_authorization_security32.

   Why: Set-Cookie is a response-only
   field (RFC 6265 3): a server uses it
   to ask a client to store a cookie, and
   a client answers with Cookie, never
   with Set-Cookie. One arriving in a
   request means a client is probing
   whether this handler, or a layer in
   front that merges response state into
   requests, will plant a cookie it
   chose -- session fixation by header --
   or a layer confused response state
   with request state. This server sets
   no cookies and ignores the field, so
   silently accepting would both land a
   post under a planted-cookie attempt
   and teach clients the field is safe
   to send here. No legal client of this
   fetch-only POST sends it: browsers
   cannot set it from fetch (a forbidden
   header name), curl and the CLI send
   Cookie at most, proxies do not add it
   to requests, and owner proof here is
   the owner-token form field, never a
   cookie.

   The only legal shape: no Set-Cookie
   field at all. Any field -- with
   attributes, empty, duplicate, or junk
   -- is refused. Cookie itself is not
   judged here.

   Header block only: the blank line ends
   it and the body is never scanned, so a
   "Set-Cookie:" line inside a posted
   body is inert. Wired only on
   POST /api/post; reads keep their
   existing contract. Forged-claim
   refusal only -- a direct non-browser
   client sends no field and can still
   claim any unreserved name, so
   exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_SET_COOKIE_SECURITY33_H
#define TC_SECURITY_SET_COOKIE_SECURITY33_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any Set-Cookie field at all,
   whatever its value, duplicates too.
   Absent is 0. len is the whole received
   request, need not be NUL-terminated;
   the header block end is located by
   byte scan (CRLFCRLF or LFLF, whichever
   ends first), and with no terminator
   the whole buffer is treated as header
   block. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0
   (request_line refuses an empty read
   first). */
int tc_security33_set_cookie_bad(
    const char *buf, size_t len);

#endif
