/* api module: judge the declared
   If request field (api-53),
   after api-52 Timeout.
   If (RFC 4918 WebDAV) makes a
   request conditional on lock
   tokens and entity tags:
   'If: (<opaquelocktoken:x>)'
   or 'If: (Not ["etag"])',
   optionally tagged with a
   resource. This origin is not
   WebDAV: it holds no locks and
   evaluates no such condition,
   so a client sending a valid
   If was silently served as if
   its condition had been met.
   The truthful answer is 400
   before the handler; resend
   without the field. No browser
   or proxy stamps it: ngrok
   adds forwarded-host fields,
   never this. (If-Match and
   If-None-Match are different
   fields, judged by api-20/21.)
   Allowed: no field, an empty
   field, or a value with no
   readable condition list --
   junk, an empty list, an
   empty token, an unbalanced
   or quoted list -- inert
   rather than refused on a
   guess, mirroring api-52.
   One readable condition list
   (parenthesised, holding a
   non-empty <token> or [etag])
   in any If field is refused
   on any method; duplicates
   combine (RFC 9110 5.3), so a
   later invalid field cancels
   nothing.
   Exact case-insensitive name
   match, so lookalikes (If2,
   X-If, If-Match) and body
   lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_IF_API53_H
#define TEAMCHAT_API_IF_API53_H
#include <stddef.h>
/* 1 if buf[0..len) declares an
   If this origin cannot honour
   (400). Absent, empty or
   invalid If is 0. Header block
   end by byte scan (CRLFCRLF or
   LFLF). NULL with len>0 is
   bad; NULL or empty buf is 0. */
int tc_api_if_bad_api53(
    const char *buf, size_t len);
#endif
