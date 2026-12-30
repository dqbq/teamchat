/* api module: judge the declared
   Repr-Digest request field
   (api-43), after api-42
   Signature. Content-Digest
   (api-27) and Want-Content-
   Digest (api-33) refuse the
   content-digest pair, but the
   Repr-Digest companion (RFC
   9530) -- a digest of the
   selected representation --
   was left inert. A client
   sending it declared an
   integrity value this origin
   never computes or verifies:
   a POST it serves lands a
   message on the form fields
   alone, silently ignoring the
   digest as if checked. The
   truthful answer is 400
   before the handler; resend
   without the field, as every
   legal client here does. No
   proxy stamps it: ngrok adds
   forwarded-host fields, never
   a Repr-Digest.
   Allowed: no field, or an
   empty/OWS-only field (no
   digest to verify). Any non-
   empty value in any Repr-
   Digest field is refused on
   any method; duplicates
   combine (RFC 9110 5.3), a
   later empty value does not
   cancel a digest. Exact case-
   insensitive name match, so
   lookalikes (Repr-Digest2,
   X-Repr-Digest, Want-Repr-
   Digest) and body lines are
   inert here.
   Pure: no socket, SQL, env
   or allocation. Routes stay
   in the entry point. */
#ifndef TEAMCHAT_API_REPR_DIGEST_API43_H
#define TEAMCHAT_API_REPR_DIGEST_API43_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   non-empty Repr-Digest this
   origin never verifies (400).
   Absent/empty is 0. Header
   block end by byte scan
   (CRLFCRLF or LFLF). NULL
   with len>0 is bad; NULL or
   empty buf is 0. */
int tc_api_repr_digest_bad_api43(
    const char *buf, size_t len);
#endif
