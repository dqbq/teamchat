/* api module: judge the declared
   If-None-Match precondition (api-21), the
   mirror api-20 left out. Nothing judged it:
   a client sending If-None-Match: * asks the
   server to proceed only if no current
   representation exists (RFC 9110 13.1.2),
   yet the request was silently served -- a
   POST landed, a GET re-sent the whole body
   -- as if no precondition had been declared.

   This server issues no ETag at all, so a
   specific tag can never match under weak
   comparison and must proceed exactly as
   today. A single star matches any current
   representation, and every known route has
   one: on GET/HEAD that is 304 (the client's
   copy stands, no body is sent), on any
   other method 412 (create-only semantics).
   The entry point scopes the verdict to
   known routes, so unknown routes keep
   their 404/405, and passes whether the
   dispatch method is GET (HEAD already
   rewritten to GET by api-13).

   Malformed shapes are 400: an empty field,
   a star mixed with tags, a repeated star,
   an unquoted or unterminated tag, or junk
   after an entry. Duplicate fields combine
   as one list (RFC 9110 5.3; empty list
   elements are ignored). The field name
   match is exact and case-insensitive, so a
   lookalike field is inert, as is an
   If-None-Match line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. This module only judges
   header bytes it is handed; routes stay in
   the entry point. ETag issuance and
   If-Modified-Since are not in this slice. */
#ifndef TEAMCHAT_API_IF_NONE_MATCH_API21_H
#define TEAMCHAT_API_IF_NONE_MATCH_API21_H
#include <stddef.h>

/* Verdict for the header block in
   buf[0..len): 0 to proceed (absent field,
   or specific tags that cannot match), 304
   for a single star when get_method is
   nonzero, 412 for a single star otherwise,
   400 when the field is malformed. len need
   not be NUL-terminated; the header block
   end is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first). NULL with
   len>0 is 400 (unverifiable); NULL/empty
   buf is 0 (the request-line guard refuses
   an empty read first). */
int tc_api_if_none_match_verdict_api21(
    const char *buf, size_t len, int get_method);

#endif
