/* proxy_connection_security30: refuse a
   legacy Proxy-Connection field at the HTTP
   boundary (security-30). Pure logic, no
   I/O, no allocation, mirroring
   connection_security29.

   Why: Proxy-Connection is the non-standard
   hop-by-hop field old clients sent to a
   proxy -- never to an origin -- naming
   connection-management tokens (keep-alive,
   close) or, in forged shapes, fields an
   intermediary should strip. security-29
   judges Connection and explicitly leaves
   Proxy-Connection unjudged, yet a layer in
   front of this server (ngrok, a corporate
   proxy) may honour it as Connection's twin
   and strip or desync exactly the fields
   this handler judges by, while this server
   itself ignores it and would serve a
   different request than that layer
   forwarded. No legal client of this
   fetch-only POST sends it to the origin:
   browsers, curl, the CLI and non-browser
   agents send at most Connection, which
   security-29 already bounds.

   The only legal shape: no Proxy-Connection
   field at all. Any field -- keep-alive or
   close included, empty, duplicate, or
   naming a sensitive field -- is refused.
   Connection itself stays security-29's and
   is not judged here.

   Header block only: the blank line ends
   it and the body is never scanned, so a
   "Proxy-Connection:" line inside a posted
   body is inert. Wired only on
   POST /api/post; reads keep their
   existing contract. Forged-claim refusal
   only -- a direct non-browser client sends
   no field and can still claim any
   unreserved name, so exact-name "you"
   impersonation remains token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_PROXY_CONNECTION_SECURITY30_H
#define TC_SECURITY_PROXY_CONNECTION_SECURITY30_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any Proxy-Connection field at
   all, whatever its value, duplicates too.
   Absent is 0. len is the whole received
   request, need not be NUL-terminated; the
   header block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the whole
   buffer is treated as header block. NULL
   with len>0 is bad (unverifiable);
   NULL/empty is 0 (request_line refuses an
   empty read first). */
int tc_security30_proxy_connection_bad(
    const char *buf, size_t len);

#endif
