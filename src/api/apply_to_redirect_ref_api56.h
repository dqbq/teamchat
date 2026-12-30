/* api module: judge the declared
   Apply-To-Redirect-Ref request
   field (api-56), after api-55
   Destination. Apply-To-
   Redirect-Ref (RFC 4437 WebDAV
   redirect references) tells the
   origin whether a method is to
   act on a redirect reference
   resource itself ('T') or on
   its target ('F'). This origin
   is not WebDAV: it has no
   redirect references and no
   target resource to redirect
   to, so a client sending a
   valid Apply-To-Redirect-Ref
   was silently served as if its
   apply-to choice had been
   honoured. The truthful answer
   is 400 before the handler;
   resend without the field. No
   browser or proxy stamps it:
   ngrok adds forwarded-host
   fields, never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly T or F -- true, yes,
   1, TT, a quoted or junk-
   suffixed token -- no readable
   instruction, inert rather
   than refused on a guess,
   mirroring api-55.
   One exact T or F (case-
   insensitive) in any Apply-To-
   Redirect-Ref field is refused
   on any method; duplicates
   combine (RFC 9110 5.3), so a
   later invalid field cancels
   nothing.
   Exact case-insensitive name
   match, so lookalikes (Apply-
   To-Redirect-Ref2, X-Apply-To-
   Redirect-Ref, Destination)
   and body lines are inert
   here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_APPLY_TO_REDIRECT_REF_API56_H
#define TEAMCHAT_API_APPLY_TO_REDIRECT_REF_API56_H
#include <stddef.h>
/* 1 if buf[0..len) declares an
   Apply-To-Redirect-Ref this
   origin cannot honour (400).
   Absent, empty or invalid
   Apply-To-Redirect-Ref is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_apply_to_redirect_ref_bad_api56(
    const char *buf, size_t len);
#endif
