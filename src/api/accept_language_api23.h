/* api module: judge the declared
   Accept-Language field against the one
   language this server authors (api-23),
   continuing api-19 Accept, api-20/21
   preconditions and api-22 Accept-Encoding.
   The server-authored representation --
   PAGE chrome and API plain text -- is
   English (message bodies are quoted user
   content, not server language), and no
   Content-Language is issued. Yet nothing
   judged Accept-Language, so a client
   declaring "en;q=0", or "*;q=0" with no
   en entry, was silently handed the exact
   language it explicitly excluded. There
   is no other language to send, so the
   entry point answers 406 before the
   handler and a refused POST lands
   nothing.

   Allowed shapes, deliberately narrow:
   - no Accept-Language field at all
     (curl, agents and the PAGE fetch);
   - an empty field or empty list
     elements, which declare no exclusion;
   - a ranges list (duplicate fields
     combine as one list, RFC 9110 5.3)
     where English is not excluded: an en
     entry with q>0 wins over "*;q=0"
     (the more specific range; RFC 4647
     basic filtering matches only "en" and
     "*" against the en tag, so "en-GB;q=0"
     excludes a dialect, not English), a
     star with q>0 covers English, and a
     list naming only other languages
     (bn and friends) still takes the
     English response, because RFC 9110
     12.5.4 lets an origin disregard the
     field and serve its default when no
     listed language matches -- refusing a
     Bangla-only browser would be
     user-hostile, so only an explicit
     exclusion is refused.
   An en entry at q=0, a star at q=0 with
   no en entry, a malformed language
   range, a non-q or duplicate parameter,
   or an out-of-grammar q is refused, the
   api-19/22 house style for a declared
   negotiation this server cannot honour.
   The field name match is exact and
   case-insensitive, so a lookalike field
   is inert, as is an Accept-Language line
   inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges header
   bytes it is handed. Actually serving
   another language is not in this slice. */
#ifndef TEAMCHAT_API_ACCEPT_LANGUAGE_API23_H
#define TEAMCHAT_API_ACCEPT_LANGUAGE_API23_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares an Accept-Language that
   explicitly excludes English, the only
   language this server authors, and must
   be refused 406. Absent, empty, or
   English-accepting fields are 0. len
   need not be NUL-terminated; the header
   block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends
   first). NULL with len>0 is bad
   (unverifiable); NULL/empty buf is 0
   (the request-line guard refuses an
   empty read first). */
int tc_api_accept_language_bad_api23(
    const char *buf, size_t len);

#endif
