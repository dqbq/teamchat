/* body_framing: refuse received bytes beyond the declared
   body extent at the HTTP boundary (security-16). Pure
   logic, no sockets/SQLite/allocation, mirroring the
   header guards beside it.

   Why: read_request stops once the header block plus the
   declared Content-Length body bytes have arrived, but
   bytes already read past that extent stay in the buffer
   and the POST handler parsed form fields from the whole
   remainder. Content-Length: 0 (or a short length) plus
   extra room/agent/body bytes in the same packet could
   therefore land a post the declared framing never
   contained, while a proxy honouring Content-Length saw
   an empty/short body and the extra bytes as the start
   of a second request. A GET carrying undeclared trailing
   bytes served the same smuggled shape as inert. That
   parser disagreement is what the neighbouring guards
   refuse for the header block, so the only safe verdict
   is refusal (400) before any handler, on any route.
   No browser, curl, or PAGE fetch sends bytes past its
   declared length on this Connection: close server.

   Scope is the received byte count only: exact-length
   bodies and header-only requests are untouched, a body
   shorter than declared is the incomplete-body verdict's
   business (POST) not this guard's, and bytes that have
   not arrived yet cannot be judged here -- the socket
   closes after the one reply either way. An invalid
   Content-Length (-2) keeps its own earlier verdict.
   Framing integrity only, not authentication: owner
   impersonation remains unsolved. */
#ifndef TC_SECURITY_BODY_FRAMING_H
#define TC_SECURITY_BODY_FRAMING_H

#include <stddef.h>

/* 1 if buf[0..len) carries body bytes beyond the declared
   extent: more received bytes after the header block
   than content_length, or any such bytes when no length
   was declared (content_length < 0). The header block
   end is located by byte scan (CRLFCRLF or LFLF,
   whichever ends first); with no terminator there is no
   body boundary to judge, so the verdict is 0 and the
   header guards own the shape. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0. */
int tc_security_body_framing_bad(const char *buf, size_t len,
                                 long content_length);

#endif
