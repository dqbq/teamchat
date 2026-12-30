/* api module: judge the declared
   Content-Digest field (api-27),
   distinct from api-26
   If-Unmodified-Since. Nothing judged
   it: a client declaring a digest of
   its request content (RFC 9530, e.g.
   "sha-256=:...:") supplies an
   integrity check the recipient is
   meant to verify against the content
   received, yet the field was silently
   ignored -- a corrupted or mismatched
   POST body landed exactly as if no
   digest had been declared. This
   server computes no content digest
   and cannot verify one, so the
   truthful answer is 400 before the
   handler, and a refused POST lands
   nothing; the client can resend
   without the field.

   Allowed shapes, deliberately narrow:
   - no Content-Digest field at all
     (curl, agents and the PAGE fetch
     send none);
   - an empty field, which declares
     no digest.
   Any non-empty value is refused,
   whatever algorithm it names and
   whether or not it is well-formed:
   an unverifiable digest and a
   malformed one are equally
   unhonoured here, and duplicate
   fields (one combined list,
   RFC 9110 5.3) declare a digest if
   any of them is non-empty. The field
   name match is exact and
   case-insensitive, so a lookalike
   field is inert, as is a
   Content-Digest line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges header
   bytes it is handed. Actually
   verifying digests (and Repr-Digest /
   Want-Content-Digest) is not in this
   slice. */
#ifndef TEAMCHAT_API_CONTENT_DIGEST_API27_H
#define TEAMCHAT_API_CONTENT_DIGEST_API27_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares a non-empty Content-Digest
   this origin cannot verify and must
   refuse 400. Absent or empty fields
   are 0. len need not be
   NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first). NULL
   with len>0 is bad (unverifiable);
   NULL/empty buf is 0 (the
   request-line guard refuses an empty
   read first). */
int tc_api_content_digest_bad_api27(
    const char *buf, size_t len);

#endif
