/* api module: judge the declared Accept field
   against the one media type a route offers
   (api-19). The page routes offer text/html and
   every /api route offers text/plain, but nothing
   judged Accept: a client declaring only
   "Accept: application/json" was silently handed
   text/plain it said it cannot use, and a client
   excluding text/plain with q=0 got it anyway.
   RFC 9110 12.5.1: when no offered representation
   is acceptable the server answers 406; the entry
   point answers that before the handler, so a
   refused POST lands nothing.

   Allowed shapes, deliberately narrow:
   - no Accept field at all (curl/agents/PAGE
     fetch send absent or */*);
   - a media-range list (duplicate fields combine
     as one list, RFC 9110 5.3) whose most
     specific range matching the offered type --
     exact, then type/*, then */* -- carries
     q>0. A more specific q=0 excludes even when
     a wildcard allows, and an exact q>0 allows
     even when text/* excludes.
   No matching range, a winning q=0, an empty
   field or entry, a malformed range/parameter,
   a duplicate or out-of-grammar q, or a quoted
   parameter value is refused. Non-q parameters
   (charset, level, v) are shape-checked, then
   ignored: this server offers one variant.
   The field name match is exact and
   case-insensitive, so a lookalike field is
   inert, as is an Accept line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. The route and its offered type
   stay in the entry point; this module only
   judges header bytes it is handed. */
#ifndef TEAMCHAT_API_ACCEPT_API19_H
#define TEAMCHAT_API_ACCEPT_API19_H
#include <stddef.h>

/* 1 if the header block in buf[0..len) declares
   an Accept that does not affirmatively allow
   offered ("text/plain" or "text/html", no
   parameters) and must be refused 406. Absent
   Accept, or a winning matching range with
   q>0, is 0. len need not be NUL-terminated;
   the header block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends first).
   NULL with len>0, or a malformed offered, is
   bad (unverifiable); NULL/empty buf is 0 (the
   request-line guard refuses an empty read
   first). */
int tc_api_accept_bad_api19(const char *buf,
                            size_t len,
                            const char *offered);

#endif
