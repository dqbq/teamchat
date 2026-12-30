/* api module: judge the declared
   TE request field (api-41), the
   transfer-coding negotiation no
   earlier arm judged, after api-40
   Signature-Input. Expect is
   judged by security expect_header
   and Prefer by api-28, and the
   Connection: te token by
   security-29, but the TE field
   itself was not: TE (RFC 9110
   10.1.4) lists the transfer
   codings the sender will accept
   in the response, plus the
   "trailers" keyword for trailer
   fields. This origin applies no
   transfer coding at all: every
   response is Content-Length
   framed, chunked request coding
   is refused by the Transfer-
   Encoding guard, and no trailer
   section is ever sent (api-31
   refuses the Trailer promise).
   Yet a TE naming gzip, deflate,
   compress or any other coding
   was silently ignored and the
   request served as if that
   response framing negotiation
   had been honoured. The
   truthful answer is 400 before
   the handler, and the client
   can resend without the field,
   as every legal client here
   already does.

   Allowed shapes, deliberately
   narrow:
   - no TE field at all (curl,
     agents and the PAGE fetch
     send none);
   - an empty or OWS-only field,
     which names no coding;
   - a list naming only the
     "trailers" keyword, with or
     without parameters: the
     sender merely accepts trailer
     fields, and this origin
     honouring that by sending
     none is exactly right, the
     api-22 identity precedent;
   - a value that is not one
     valid t-codings list --
     garbage, a quoted name, a
     name with an inner space --
     which names no readable
     coding, so it is inert here
     rather than refused on a
     guess.
   One valid list naming any
   coding other than "trailers"
   in any TE field is refused,
   whatever codings it names and
   on any method: duplicate
   fields combine into one list
   (RFC 9110 5.3), so a coding
   in any of them declares the
   negotiation, and a later
   "trailers" does not cancel
   it. The field name match is
   exact and case-insensitive,
   so a lookalike field (TE2,
   X-TE) is inert, as is a TE
   line inside a body.

   Pure: no socket, no SQL, no env,
   no allocation. Routes stay in
   the entry point; this module
   only judges header bytes it is
   handed. Applying a transfer
   coding is not in this slice. */
#ifndef TEAMCHAT_API_TE_API41_H
#define TEAMCHAT_API_TE_API41_H
#include <stddef.h>

/* 1 if the header block in
   buf[0..len) declares a TE
   list naming a transfer coding
   other than "trailers", a
   response framing this origin
   never applies and must refuse
   400. Absent, empty, trailers-
   only or unreadable fields are
   0. len need not be
   NUL-terminated; the header
   block end is located by byte
   scan (CRLFCRLF or LFLF,
   whichever ends first). NULL
   with len>0 is bad
   (unverifiable); NULL/empty buf
   is 0 (the request-line guard
   refuses an empty read first). */
int tc_api_te_bad_api41(
    const char *buf, size_t len);

#endif
