/* api module: judge the declared
   Brief request field (api-63),
   after api-62 CalDAV-Timezones.
   Brief (RFC 8144 Appendix A,
   legacy WebDAV) asks the origin
   for a brief response, omitting
   unchanged properties from a
   multistatus reply:
   Brief = "t" / "f". It was
   superseded by Prefer:
   return=minimal. This origin is
   not WebDAV: it returns no
   multistatus data and shapes no
   brief reply, so a client
   sending a valid choice was
   silently served as if its
   brief choice had been honoured.
   The truthful answer is 400
   before the handler; resend
   without the field. No browser
   or proxy stamps it: ngrok adds
   forwarded-host fields, never
   this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly t or f -- true, false,
   yes, 1, tt, a quoted or junk-
   suffixed token -- no readable
   instruction, inert rather
   than refused on a guess,
   mirroring api-62.
   One exact t or f (case-
   insensitive) in any Brief
   field is refused on any
   method; duplicates combine
   (RFC 9110 5.3), so a later
   invalid field cancels nothing.
   Exact case-insensitive name
   match, so lookalikes (Brie,
   Briefs, X-Brief, CalDAV-
   Timezones) and body lines
   are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_BRIEF_API63_H
#define TEAMCHAT_API_BRIEF_API63_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Brief this origin cannot
   honour (400). Absent, empty
   or invalid choice is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_brief_bad_api63(
    const char *buf, size_t len);
#endif
