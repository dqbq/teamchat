/* api module: judge the declared
   Want-Digest request field
   (api-47), after api-46
   Content-MD5. Want-Content-
   Digest (api-33) refuses the
   modern response-digest
   preference, but its deprecated
   predecessor Want-Digest
   (RFC 3230, obsoleted by the
   digest fields) was left inert:
   a client sending
   "Want-Digest: sha-256" asks
   this origin to send a Digest
   of the response so it can
   verify integrity, yet this
   origin computes no digest and
   never sends that field.
   Silently serving it gave false
   assurance integrity was
   covered. The truthful answer
   is 400 before the handler;
   resend without the field. No
   browser or proxy stamps it:
   ngrok adds forwarded-host
   fields, never this.
   Allowed: no field, an empty
   field, a valid list whose
   weights are all q=0 (explicitly
   wants no digest), or a value
   that is not exactly one valid
   Want-Digest list -- garbage,
   empty member, bad weight,
   weight over 1, a parameter
   other than q, or one bad
   member among good ones -- no
   readable preference, inert
   rather than refused on a
   guess, mirroring api-33/46.
   One valid list (RFC 3230:
   comma-separated algorithm
   tokens, each optionally
   ";q=" a qvalue 0..1) holding
   at least one bare algorithm
   or positive weight in any
   Want-Digest field is refused
   on any method; duplicates
   combine (RFC 9110 5.3), so a
   later q=0 cancels nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Want-Digest2, X-Want-Digest,
   Want-Content-Digest, Digest)
   and body lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in the
   entry point. */
#ifndef TEAMCHAT_API_WANT_DIGEST_API47_H
#define TEAMCHAT_API_WANT_DIGEST_API47_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Want-Digest preference this
   origin cannot honour (400).
   Absent, empty, all-q=0 or
   invalid-list is 0. Header
   block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_want_digest_bad_api47(
    const char *buf, size_t len);
#endif
