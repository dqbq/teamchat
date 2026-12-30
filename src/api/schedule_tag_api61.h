/* api module: judge the declared
   Schedule-Tag request field
   (api-61), after api-60
   If-Schedule-Tag-Match.
   Schedule-Tag (RFC 6638 sec
   8.2, CalDAV scheduling) is a
   response field carrying the
   scheduling object resource's
   current tag:
   Schedule-Tag = "Schedule-Tag"
   ":" opaque-tag, one quoted-
   string. This origin is not
   CalDAV: it has no scheduling
   object resources and issues
   no schedule-tag, so a client
   sending a valid tag in a
   request was silently served
   as if it meant something
   here. The truthful answer is
   400 before the handler;
   resend without the field. No
   browser or proxy stamps it:
   ngrok adds forwarded-host
   fields, never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one non-empty quoted
   tag -- unquoted, empty-quoted,
   unterminated or junk-suffixed
   -- no readable tag, inert
   rather than refused on a
   guess, mirroring api-60.
   One exact quoted tag in any
   Schedule-Tag field is refused
   on any method; duplicates
   combine (RFC 9110 5.3), so a
   later invalid field cancels
   nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Schedule-Tags, X-Schedule-Tag,
   If-Schedule-Tag-Match) and
   body lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_SCHEDULE_TAG_API61_H
#define TEAMCHAT_API_SCHEDULE_TAG_API61_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Schedule-Tag this origin
   cannot honour (400). Absent,
   empty or invalid tag is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_schedule_tag_bad_api61(
    const char *buf, size_t len);
#endif
