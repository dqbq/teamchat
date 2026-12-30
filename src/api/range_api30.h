/* api module: judge the declared Range
   request field (api-30), the partial-
   content request no earlier api arm
   judged, after api-29 If-Modified-Since.
   Nothing judged it: a client sending
   "Range: bytes=0-99" on GET asks for a
   206 partial response (RFC 9110 14.2),
   yet the request was silently served
   the full 200 representation as if no
   range had been declared, so the client
   cannot tell "whole resource" from
   "range ignored" without re-reading
   headers it may not check. This server
   generates every known route dynamically
   and implements no partial content, no
   Content-Range and no multipart ranges,
   so it cannot honour the declaration;
   the truthful answer is 400 before the
   handler, and the client can resend
   without the field to get the whole
   representation deliberately.

   Allowed shapes, deliberately narrow:
   - no Range field at all (curl, agents
     and the PAGE fetch send none);
   - a range unit this origin does not
     understand ("items=0-9"), which
     RFC 9110 14.2 says a recipient MUST
     ignore;
   - a value that is not one valid byte
     range set -- empty, garbage, a
     reversed "9-2", a zero suffix "-0",
     or duplicate fields whose combined
     value is no range set -- which
     RFC 9110 14.2 says MUST be ignored;
   - the field present alongside an
     If-Range field: with no validator
     issued here the If-Range condition
     cannot be shown to match, so the
     range would be ignored anyway;
   - any method other than GET/HEAD,
     where this server applies no range
     semantics, so a POST carrying it
     lands as before.
   One valid byte range set (RFC 9110
   14.1.2: "bytes=" then a list of
   first-last, first- or -suffix specs,
   empty list elements tolerated per the
   list rule) on GET/HEAD with no If-Range
   is refused. The field name match is
   exact and case-insensitive, so a
   lookalike field is inert, as is a
   Range line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point, which also passes whether the
   dispatch method is GET (HEAD already
   rewritten to GET, as api-29); this
   module only judges header bytes it is
   handed. Serving 206 partial content is
   not in this slice. */
#ifndef TEAMCHAT_API_RANGE_API30_H
#define TEAMCHAT_API_RANGE_API30_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares a byte Range this origin
   cannot honour and must refuse 400.
   Absent, If-Range-shadowed, unknown-unit,
   not-a-valid-range-set, or non-GET
   (get_method == 0) fields are 0. len
   need not be NUL-terminated; the header
   block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends
   first). NULL with len>0 is bad
   (unverifiable); NULL/empty buf is 0
   (the request-line guard refuses an
   empty read first). */
int tc_api_range_bad_api30(
    const char *buf, size_t len, int get_method);

#endif
