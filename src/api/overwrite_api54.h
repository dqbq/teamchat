/* api module: judge the declared
   Overwrite request field
   (api-54), after api-53 If.
   Overwrite (RFC 4918 WebDAV)
   tells COPY/MOVE whether an
   existing destination resource
   may be replaced: 'Overwrite:
   T' or 'Overwrite: F'. This
   origin is not WebDAV: it has
   no collections, no COPY/MOVE
   and no destination resource,
   so a client sending a valid
   Overwrite was silently served
   as if its replace-or-refuse
   instruction had been honoured.
   The truthful answer is 400
   before the handler; resend
   without the field. No browser
   or proxy stamps it: ngrok
   adds forwarded-host fields,
   never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly T or F -- true, yes,
   1, TT, a quoted or junk-
   suffixed token -- no readable
   instruction, inert rather
   than refused on a guess,
   mirroring api-53.
   One exact T or F (case-
   insensitive) in any Overwrite
   field is refused on any
   method; duplicates combine
   (RFC 9110 5.3), so a later
   invalid field cancels
   nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Overwrite2, X-Overwrite, If)
   and body lines are inert
   here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_OVERWRITE_API54_H
#define TEAMCHAT_API_OVERWRITE_API54_H
#include <stddef.h>
/* 1 if buf[0..len) declares an
   Overwrite this origin cannot
   honour (400). Absent, empty
   or invalid Overwrite is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_overwrite_bad_api54(
    const char *buf, size_t len);
#endif
