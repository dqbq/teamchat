/* api module: judge the declared
   Content-MD5 request field
   (api-46), after api-45
   HTTP2-Settings. Content-Digest
   (api-27) refuses the modern
   digest field, but its deprecated
   predecessor was left inert: a
   client sending "Content-MD5:
   1B2M2Y8AsgTpgAmY7PhCfg=="
   declares an MD5 of the body
   (RFC 1864, obsoleted by the
   digest fields) and expects this
   origin to verify the body
   against it, yet this origin
   never computes or checks any
   MD5. Silently serving it gave
   false assurance that the body
   was integrity-checked. The
   truthful answer is 400 before
   the handler; resend without the
   field, or with a digest this
   origin actually judges. No
   browser or proxy stamps it:
   ngrok adds forwarded-host
   fields, never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one valid Content-MD5
   -- garbage, inner space,
   quoted, unpadded, single "=",
   base64url spelling, or a
   length no 128-bit digest has
   -- no readable digest, inert
   rather than refused on a
   guess, mirroring api-45.
   One valid digest (22 base64
   characters plus "==" padding,
   decoding to the 16 bytes of an
   MD5) in any Content-MD5 field
   is refused on any method;
   duplicates combine (RFC 9110
   5.3), so a valid digest in any
   of them declares the check.
   Exact case-insensitive name
   match, so lookalikes
   (Content-MD52, X-Content-MD5,
   Content-Digest, Content-Type)
   and body lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in the
   entry point. */
#ifndef TEAMCHAT_API_CONTENT_MD5_API46_H
#define TEAMCHAT_API_CONTENT_MD5_API46_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Content-MD5 digest this origin
   cannot honour (400). Absent,
   empty or invalid-digest is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_content_md5_bad_api46(
    const char *buf, size_t len);
#endif
