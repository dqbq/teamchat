/* api module: judge the declared
   Cache-Control request directives
   (api-25), continuing api-19..24
   declared-negotiation guards. Every
   response this server sends carries
   Cache-Control: no-store, so no stored
   response can ever exist for a cache
   to answer from, and this origin is
   not a cache. Yet nothing judged the
   request Cache-Control, so a client
   declaring "only-if-cached" -- which
   RFC 9111 5.2.1.7 defines as "the
   client only wishes to obtain a
   stored response", answered 504 when
   none is available -- was silently
   handed a fresh origin response, and
   a POST even landed, the exact
   origin contact the directive exists
   to forbid. There is no stored
   response to give, so the entry
   point answers 504 before the
   handler and a refused POST lands
   nothing.

   Allowed shapes, deliberately narrow:
   - no Cache-Control field at all
     (curl, agents and the PAGE fetch);
   - an empty field or empty list
     elements, which declare nothing;
   - any directive list (duplicate
     fields combine as one list,
     RFC 9110 5.3) without an
     only-if-cached directive:
     no-cache, no-store, max-age and
     friends are already honoured by
     the fresh, no-store origin
     response, and unknown extension
     directives are inert. A quoted
     extension value is one list
     element even when it contains a
     comma or the directive name as
     text, so it cannot forge the
     directive.
   An only-if-cached directive, in any
   case, alone or among others, with
   or without an argument, is refused.
   The field name match is exact and
   case-insensitive, so a lookalike
   field is inert, as is a
   Cache-Control line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges header
   bytes it is handed. Actually storing
   responses is not in this slice: the
   no-store contract stands. */
#ifndef TEAMCHAT_API_CACHE_CONTROL_API25_H
#define TEAMCHAT_API_CACHE_CONTROL_API25_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares an only-if-cached
   Cache-Control directive, which this
   no-store origin cannot honour and
   must refuse 504. Absent, empty, or
   only-if-cached-free fields are 0.
   len need not be NUL-terminated; the
   header block end is located by byte
   scan (CRLFCRLF or LFLF, whichever
   ends first). NULL with len>0 is bad
   (unverifiable); NULL/empty buf is 0
   (the request-line guard refuses an
   empty read first). */
int tc_api_cache_control_only_if_cached_api25(
    const char *buf, size_t len);

#endif
