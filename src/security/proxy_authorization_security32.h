/* proxy_authorization_security32: refuse
   a Proxy-Authorization field at the HTTP
   boundary (security-32). Pure logic, no
   I/O, no allocation, mirroring
   keep_alive_security31.

   Why: Proxy-Authorization carries
   credentials meant for a proxy hop, not
   this origin (RFC 9110 11.7.2). A proxy
   that honoured it must strip it before
   forwarding; one reaching here means a
   layer in front forwarded proxy
   credentials to the origin, or a client
   is probing whether this handler will
   mistake proxy credentials for origin
   authentication. This server ignores
   it, so silently accepting would both
   land a post under leaked credentials
   and teach clients the field is safe to
   send here. No legal client of this
   fetch-only POST sends it: browsers
   cannot set it from fetch, curl and the
   CLI address proxy credentials to the
   proxy, and owner proof here is the
   owner-token form field, never a header.

   The only legal shape: no
   Proxy-Authorization field at all. Any
   field -- Basic, Bearer, empty,
   duplicate, or junk -- is refused.
   Authorization itself is not judged
   here.

   Header block only: the blank line ends
   it and the body is never scanned, so a
   "Proxy-Authorization:" line inside a
   posted body is inert. Wired only on
   POST /api/post; reads keep their
   existing contract. Forged-claim
   refusal only -- a direct non-browser
   client sends no field and can still
   claim any unreserved name, so
   exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_PROXY_AUTHORIZATION_SECURITY32_H
#define TC_SECURITY_PROXY_AUTHORIZATION_SECURITY32_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any Proxy-Authorization field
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
int tc_security32_proxy_authorization_bad(
    const char *buf, size_t len);

#endif
