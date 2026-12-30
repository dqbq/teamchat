/* api module: judge the declared
   Want-Repr-Digest request field
   (api-44), after api-43
   Repr-Digest. Want-Content-
   Digest (api-33) and Repr-Digest
   (api-43) refuse their halves of
   RFC 9530, but Want-Repr-Digest
   was left inert as a lookalike
   in both. A client sending
   "Want-Repr-Digest: sha-256=10"
   asks this origin to send a
   Repr-Digest of the selected
   representation so it can verify
   integrity, yet this origin
   computes no digest and never
   sends that field. Silently
   serving it gave false assurance.
   The truthful answer is 400
   before the handler; resend
   without the field. No proxy
   stamps it: ngrok adds forwarded-
   host fields, never this.
   Allowed: no field, an empty
   field, a valid preference
   dictionary all of whose
   preferences are 0 (explicitly
   wants no digest), or a value
   that is not exactly one valid
   preference dictionary (garbage,
   bare algorithm, upper-case key,
   negative/over-10, quoted or
   decimal value, parameter, empty
   member, one bad member among
   good) -- no readable preference,
   inert rather than refused on a
   guess, mirroring api-33.
   One valid dictionary (RFC 9530:
   Structured Fields dictionary of
   lower-case algorithm keys to an
   integer preference 0..10)
   holding a positive preference
   in any Want-Repr-Digest field
   is refused on any method;
   duplicates combine (RFC 9110
   5.3), a later 0 does not cancel
   an earlier positive. Exact case-
   insensitive name match, so
   lookalikes (Want-Repr-Digest2,
   X-Want-Repr-Digest, Repr-Digest,
   Want-Content-Digest) and body
   lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in the
   entry point. */
#ifndef TEAMCHAT_API_WANT_REPR_DIGEST_API44_H
#define TEAMCHAT_API_WANT_REPR_DIGEST_API44_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Want-Repr-Digest preference
   this origin cannot honour
   (400). Absent, empty, all-zero
   or invalid-dictionary is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_want_repr_digest_bad_api44(
    const char *buf, size_t len);
#endif
