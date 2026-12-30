/* api module: judge the declared
   If-Modified-Since precondition
   (api-29), the date precondition
   api-20 If-Match, api-21
   If-None-Match and api-26
   If-Unmodified-Since left unjudged,
   after api-28 Prefer. Nothing judged
   it: a client sending a valid
   HTTP-date on GET/HEAD asks for 304
   if the selected representation has
   not been modified since that date
   (RFC 9110 13.1.3), yet the request
   was silently served 200 as if no
   precondition had been declared, so
   the client cannot tell "modified"
   from "precondition ignored". This
   server issues no Last-Modified
   validator and every known route is
   dynamic, so it can neither prove
   the representation unmodified (304)
   nor honestly claim it changed; the
   truthful answer is 400 before the
   handler, and the client can resend
   without the field.

   Allowed shapes, deliberately narrow:
   - no If-Modified-Since field at
     all (curl, agents and the PAGE
     fetch send none);
   - a value that is not one valid
     HTTP-date -- empty, garbage, an
     impossible day, or duplicate
     fields whose combined value is no
     date -- which RFC 9110 13.1.3
     says a recipient MUST ignore;
   - the field present alongside an
     If-None-Match field, which
     RFC 9110 13.2.2 precedence ignores
     (the api-21 arm judges
     If-None-Match first);
   - any method other than GET/HEAD,
     which RFC 9110 13.1.3 says MUST
     ignore this precondition, so a
     POST carrying it lands as before.
   One valid HTTP-date (IMF-fixdate,
   RFC 850, or asctime, RFC 9110
   5.6.7; weekday/date agreement is
   not checked) on GET/HEAD with no
   If-None-Match is refused. The field
   name match is exact and
   case-insensitive, so a lookalike
   field is inert, as is an
   If-Modified-Since line inside a
   body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point, which also passes whether
   the dispatch method is GET (HEAD
   already rewritten to GET by api-13,
   as api-21); this module only judges
   header bytes it is handed. Issuing
   a Last-Modified validator is not in
   this slice. */
#ifndef TEAMCHAT_API_IF_MODIFIED_SINCE_API29_H
#define TEAMCHAT_API_IF_MODIFIED_SINCE_API29_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares an If-Modified-Since
   precondition this validator-free
   origin cannot honour and must refuse
   400. Absent, If-None-Match-shadowed,
   not-a-valid-HTTP-date, or non-GET
   (get_method == 0) fields are 0. len
   need not be NUL-terminated; the
   header block end is located by byte
   scan (CRLFCRLF or LFLF, whichever
   ends first). NULL with len>0 is bad
   (unverifiable); NULL/empty buf is 0
   (the request-line guard refuses an
   empty read first). */
int tc_api_if_modified_since_bad_api29(
    const char *buf, size_t len, int get_method);

#endif
