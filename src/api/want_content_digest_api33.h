/* api module: judge the declared
   Want-Content-Digest request field
   (api-33), the response-digest
   preference no earlier arm judged,
   after api-32 Upgrade; api-27 named
   this field out of its slice. A
   client sending
   "Want-Content-Digest: sha-256=10"
   (RFC 9530) asks this origin to send
   a Content-Digest of the response
   content so it can verify integrity,
   yet this origin computes no digest
   and never sends that field. The
   preference was silently ignored and
   the response served with no digest
   to verify against, so a client
   could believe integrity was covered
   when nothing was. The truthful
   answer is 400 before the handler,
   and the client can resend without
   the field.

   Allowed shapes, deliberately narrow:
   - no Want-Content-Digest field at
     all (curl, agents and the PAGE
     fetch send none);
   - an empty field, which names no
     algorithm;
   - a valid preference dictionary
     whose preferences are all 0,
     which explicitly wants no digest;
   - a value that is not exactly one
     valid preference dictionary --
     garbage, a bare algorithm with no
     preference, an upper-case key, a
     negative or over-10 preference, a
     quoted or decimal value, a
     parameter, an empty member, or
     one bad member among good ones --
     which names no readable
     preference, so it is inert here
     rather than refused on a guess.
   One valid dictionary (RFC 9530: a
   Structured Fields dictionary of
   algorithm keys, each a lower-case
   key, to an integer preference
   0..10) holding at least one
   positive preference in any
   Want-Content-Digest field is
   refused, whatever algorithms it
   names and on any method: duplicate
   fields combine (RFC 9110 5.3), and
   a later 0 does not cancel an
   earlier positive declaration. The
   field name match is exact and
   case-insensitive, so a lookalike
   field (Want-Repr-Digest included)
   is inert, as is a line inside a
   body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges
   header bytes it is handed. Sending
   a Content-Digest is not in this
   slice. */
#ifndef TEAMCHAT_API_WANT_CONTENT_DIGEST_API33_H
#define TEAMCHAT_API_WANT_CONTENT_DIGEST_API33_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares a Want-Content-Digest
   preference this origin cannot
   honour and must refuse 400. Absent,
   empty, all-zero or
   not-a-valid-preference-dictionary
   fields are 0. len need not be
   NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first). NULL
   with len>0 is bad (unverifiable);
   NULL/empty buf is 0 (the
   request-line guard refuses an empty
   read first). */
int tc_api_want_content_digest_bad_api33(
    const char *buf, size_t len);

#endif
