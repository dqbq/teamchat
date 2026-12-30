/* api module: judge the declared If-Match
   precondition (api-20). Nothing judged it:
   a client sending If-Match with a specific
   entity-tag asks the server to proceed only
   if that validator still matches (RFC 9110
   13.1.1), yet the request was silently
   served -- a POST landed -- as if no
   precondition had been declared. This
   server issues no ETag at all, so a
   specific tag can never match under strong
   comparison, and a weak tag never matches
   strong comparison either; the truthful
   answer is 412, not silent success.

   Allowed shapes, deliberately narrow:
   - no If-Match field at all (curl, agents
     and the PAGE fetch send none);
   - a single star, which matches any
     current representation, so it proceeds
     on a route that exists (the entry point
     scopes the verdict to known routes, so
     unknown routes keep their 404/405).
   A specific strong or weak tag, or a list
   of them (duplicate fields combine as one
   list, RFC 9110 5.3; empty list elements
   are ignored), is 412. An empty field, a
   star mixed with tags, a repeated star, an
   unquoted tag, or any other malformed
   entry is 400. The field name match is
   exact and case-insensitive, so a lookalike
   field is inert, as is an If-Match line
   inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. This module only judges header
   bytes it is handed; routes stay in the
   entry point. If-None-Match and ETag
   issuance are not in this slice. */
#ifndef TEAMCHAT_API_IF_MATCH_API20_H
#define TEAMCHAT_API_IF_MATCH_API20_H
#include <stddef.h>

/* Verdict for the header block in
   buf[0..len): 0 to proceed (absent field,
   or a single star), 412 when a specific
   tag precondition cannot match, 400 when
   the field is malformed. len need not be
   NUL-terminated; the header block end is
   located by byte scan (CRLFCRLF or LFLF,
   whichever ends first). NULL with len>0 is
   400 (unverifiable); NULL/empty buf is 0
   (the request-line guard refuses an empty
   read first). */
int tc_api_if_match_verdict_api20(const char *buf,
                                  size_t len);

#endif
