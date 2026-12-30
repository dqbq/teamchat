/* api module: judge the declared
   A-IM request field (api-48),
   after api-47 Want-Digest.
   A-IM (RFC 3229 delta encoding)
   asks this origin to answer
   with an instance manipulation
   -- a delta (vcdiff, diffe,
   feed) against a base instance
   the client already holds --
   and to say so in an IM field.
   This origin stores no base
   instances, computes no delta
   and never sends IM, so a
   client sending "A-IM: vcdiff"
   was silently served a full
   response as if delta encoding
   had been negotiated. The
   truthful answer is 400 before
   the handler; resend without
   the field. No browser or
   proxy stamps it: ngrok adds
   forwarded-host fields, never
   this.
   Allowed: no field, an empty
   field, a valid list whose
   weights are all q=0 (explicitly
   wants no manipulation), or a
   value that is not exactly one
   valid A-IM list -- garbage,
   empty member, bad weight,
   weight over 1, a parameter
   other than q, or one bad
   member among good ones -- no
   readable preference, inert
   rather than refused on a
   guess, mirroring api-47.
   One valid list (RFC 3229:
   comma-separated manipulation
   tokens, each optionally
   ";q=" a qvalue 0..1) holding
   at least one bare manipulation
   or positive weight in any
   A-IM field is refused on any
   method; duplicates combine
   (RFC 9110 5.3), so a later
   q=0 cancels nothing.
   Exact case-insensitive name
   match, so lookalikes (A-IM2,
   X-A-IM, IM, Want-Digest) and
   body lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in the
   entry point. */
#ifndef TEAMCHAT_API_A_IM_API48_H
#define TEAMCHAT_API_A_IM_API48_H
#include <stddef.h>
/* 1 if buf[0..len) declares an
   A-IM preference this origin
   cannot honour (400). Absent,
   empty, all-q=0 or invalid-list
   is 0. Header block end by
   byte scan (CRLFCRLF or LFLF).
   NULL with len>0 is bad; NULL
   or empty buf is 0. */
int tc_api_a_im_bad_api48(
    const char *buf, size_t len);
#endif
