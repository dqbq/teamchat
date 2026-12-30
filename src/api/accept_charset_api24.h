/* api module: judge the declared
   Accept-Charset field against the one
   charset this server authors (api-24),
   continuing api-19 Accept, api-22
   Accept-Encoding and api-23
   Accept-Language. The representation --
   PAGE (declared charset=utf-8) and API
   plain text carrying quoted message
   bodies -- is UTF-8, and no transcoding
   exists. Yet nothing judged
   Accept-Charset, so a client declaring
   "utf-8;q=0", or "*;q=0" with no utf-8
   entry, was silently handed the exact
   charset it explicitly excluded. There
   is no other charset to send, so the
   entry point answers 406 before the
   handler and a refused POST lands
   nothing.

   Allowed shapes, deliberately narrow:
   - no Accept-Charset field at all
     (curl, agents and the PAGE fetch;
     modern browsers no longer send it);
   - an empty field or empty list
     elements, which declare no exclusion;
   - a charset list (duplicate fields
     combine as one list, RFC 9110 5.3)
     where UTF-8 is not excluded: a
     utf-8 entry (the utf8 alias folds
     the same) with q>0 wins over
     "*;q=0" as the more specific entry,
     a star with q>0 covers UTF-8, and
     a list naming only other charsets
     still takes the UTF-8 response,
     the api-22/23 house rule that only
     an explicit exclusion is refused --
     refusing a legacy-charset-only
     client outright would be hostile
     when UTF-8 is a superset of the
     ASCII it can already read.
   A utf-8/utf8 entry at q=0, a star at
   q=0 with no utf-8 entry, a malformed
   charset token, a non-q or duplicate
   parameter, or an out-of-grammar q is
   refused, the api-19/22/23 house style
   for a declared negotiation this
   server cannot honour. The field name
   match is exact and case-insensitive,
   so a lookalike field is inert, as is
   an Accept-Charset line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges header
   bytes it is handed. Actually serving
   another charset is not in this slice. */
#ifndef TEAMCHAT_API_ACCEPT_CHARSET_API24_H
#define TEAMCHAT_API_ACCEPT_CHARSET_API24_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares an Accept-Charset that
   explicitly excludes UTF-8, the only
   charset this server authors, and must
   be refused 406. Absent, empty, or
   UTF-8-accepting fields are 0. len
   need not be NUL-terminated; the header
   block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends
   first). NULL with len>0 is bad
   (unverifiable); NULL/empty buf is 0
   (the request-line guard refuses an
   empty read first). */
int tc_api_accept_charset_bad_api24(
    const char *buf, size_t len);

#endif
