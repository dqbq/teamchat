/* api module: judge the declared
   If-Unmodified-Since precondition
   (api-26), the date precondition
   api-20 If-Match and api-21
   If-None-Match left unjudged, after
   api-25 Cache-Control. Nothing judged
   it: a client sending a valid
   HTTP-date asks the server to proceed
   only if the selected representation
   has not been modified since that
   date (RFC 9110 13.1.4), yet the
   request was silently served -- a
   POST landed -- as if no precondition
   had been declared. This server
   issues no Last-Modified validator
   and every known route is dynamic,
   so it cannot prove the representation
   unmodified since any date; the
   truthful answer is 412 before the
   handler, and a refused POST lands
   nothing.

   Allowed shapes, deliberately narrow:
   - no If-Unmodified-Since field at
     all (curl, agents and the PAGE
     fetch send none);
   - the field present alongside an
     If-Match field, which RFC 9110
     13.2.2 precedence ignores (the
     api-20 arm judges If-Match first);
   - a value that is not one valid
     HTTP-date -- empty, garbage, an
     impossible day, or duplicate
     fields whose combined value is no
     date -- which RFC 9110 13.1.4
     says a recipient MUST ignore.
   One valid HTTP-date (IMF-fixdate,
   RFC 850, or asctime, RFC 9110
   5.6.7; weekday/date agreement is
   not checked) with no If-Match is
   refused. The field name match is
   exact and case-insensitive, so a
   lookalike field is inert, as is an
   If-Unmodified-Since line inside a
   body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges header
   bytes it is handed. Issuing a
   Last-Modified validator and
   If-Modified-Since are not in this
   slice. */
#ifndef TEAMCHAT_API_IF_UNMODIFIED_SINCE_API26_H
#define TEAMCHAT_API_IF_UNMODIFIED_SINCE_API26_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares an If-Unmodified-Since
   precondition this validator-free
   origin cannot prove and must refuse
   412. Absent, If-Match-shadowed, or
   not-a-valid-HTTP-date fields are 0.
   len need not be NUL-terminated; the
   header block end is located by byte
   scan (CRLFCRLF or LFLF, whichever
   ends first). NULL with len>0 is bad
   (unverifiable); NULL/empty buf is 0
   (the request-line guard refuses an
   empty read first). */
int tc_api_if_unmodified_since_bad_api26(
    const char *buf, size_t len);

#endif
