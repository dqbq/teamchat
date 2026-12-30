/* api module: judge the declared
   Accept-Encoding field against the one
   content coding this server sends (api-22),
   continuing api-19 Accept and api-20/21
   preconditions. This server never applies a
   content coding: every representation goes
   out as identity. Yet nothing judged
   Accept-Encoding, so a client declaring
   "identity;q=0" -- or "*;q=0" with no
   identity entry -- was silently handed the
   exact coding it excluded. RFC 9110 12.5.3
   rule 2: an uncoded representation is
   acceptable by default unless identity is
   specifically excluded that way, and an
   origin with no acceptable coding listed
   SHOULD send uncoded unless identity is
   indicated unacceptable. When identity is
   excluded there is nothing truthful left
   to send, so the entry point answers 406
   before the handler and a refused POST
   lands nothing.

   Allowed shapes, deliberately narrow:
   - no Accept-Encoding field at all (curl,
     agents and the PAGE fetch send absent
     or a coding list without identity q=0);
   - an empty field, which RFC 9110 12.5.3
     says means no coding is wanted, so
     identity is exactly right;
   - a codings list (duplicate fields
     combine as one list, RFC 9110 5.3;
     empty list elements are ignored) where
     identity is not excluded: an identity
     entry with q>0 wins over "*;q=0" (the
     more specific entry), a star with q>0
     covers identity, and a list naming
     only other codings (gzip and friends)
     still takes the uncoded response.
   An identity entry at q=0, a star at q=0
   with no identity entry, a malformed
   coding, a non-q or duplicate parameter,
   or an out-of-grammar q is refused, the
   api-19 house style for a declared
   negotiation this server cannot honour.
   The field name match is exact and
   case-insensitive, so a lookalike field
   is inert, as is an Accept-Encoding line
   inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges header
   bytes it is handed. Actually applying a
   coding (gzip) is not in this slice. */
#ifndef TEAMCHAT_API_ACCEPT_ENCODING_API22_H
#define TEAMCHAT_API_ACCEPT_ENCODING_API22_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares an Accept-Encoding that excludes
   identity, the only coding this server
   sends, and must be refused 406. Absent,
   empty, or identity-accepting fields are
   0. len need not be NUL-terminated; the
   header block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends
   first). NULL with len>0 is bad
   (unverifiable); NULL/empty buf is 0 (the
   request-line guard refuses an empty read
   first). */
int tc_api_accept_encoding_bad_api22(
    const char *buf, size_t len);

#endif
