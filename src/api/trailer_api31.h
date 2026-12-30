/* api module: judge the declared Trailer
   request field (api-31), the trailer-
   section declaration no earlier api arm
   judged, after api-30 Range. Nothing
   judged it: a client sending
   "Trailer: X-Checksum" declares
   (RFC 9110 6.5.1) that fields named
   there will arrive in a trailer section
   after the message body, yet this
   origin reads no trailer section at
   all -- chunked transfer coding is
   refused by the Transfer-Encoding
   guard and every body here is framed
   by Content-Length, so no trailer
   section can ever be delivered or
   read. The declaration was silently
   ignored and the request served as if
   the promised fields did not matter,
   so a client could believe e.g. a
   checksum or signature trailer had
   been received and checked when it
   had not. The truthful answer is 400
   before the handler, and the client
   can resend without the field (and
   put anything that matters in the
   header section or the body).

   Allowed shapes, deliberately narrow:
   - no Trailer field at all (curl,
     agents and the PAGE fetch send
     none);
   - an empty field, which names no
     trailer field;
   - a value that is not one valid
     field-name list -- garbage, a
     quoted name, a name with an inner
     space or "=" -- which declares no
     readable trailer field name, so it
     is inert here rather than refused
     on a guess.
   One valid field-name list (RFC 9110
   6.5.1: "#" list of field-names, each
   a token; empty list elements
   tolerated per the list rule) in any
   Trailer field is refused, whatever
   names it lists and on any method:
   duplicate fields combine into one
   list (RFC 9110 5.3), so a valid list
   in any of them declares trailers.
   The field name match is exact and
   case-insensitive, so a lookalike
   field is inert, as is a Trailer line
   inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges
   header bytes it is handed. Reading
   an actual trailer section is not in
   this slice. */
#ifndef TEAMCHAT_API_TRAILER_API31_H
#define TEAMCHAT_API_TRAILER_API31_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares a Trailer field-name list
   this origin cannot receive and must
   refuse 400. Absent, empty or
   not-a-valid-field-name-list fields
   are 0. len need not be
   NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first). NULL
   with len>0 is bad (unverifiable);
   NULL/empty buf is 0 (the
   request-line guard refuses an empty
   read first). */
int tc_api_trailer_bad_api31(
    const char *buf, size_t len);

#endif
