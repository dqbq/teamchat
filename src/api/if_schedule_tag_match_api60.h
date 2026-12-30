/* api module: judge the declared
   If-Schedule-Tag-Match request
   field (api-60), after api-59
   Schedule-Reply. If-Schedule-
   Tag-Match (RFC 6638 sec 8.3,
   CalDAV scheduling) makes a
   method conditional on the
   scheduling object resource
   still carrying the Schedule-Tag
   the client last saw:
   If-Schedule-Tag-Match =
   "If-Schedule-Tag-Match" ":"
   opaque-tag, one quoted-string.
   This origin is not CalDAV: it
   has no scheduling object
   resources and no schedule-tag
   to match, so a client sending
   a valid tag was silently
   served as if its precondition
   had been checked. The truthful
   answer is 400 before the
   handler; resend without the
   field. No browser or proxy
   stamps it: ngrok adds
   forwarded-host fields, never
   this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one non-empty quoted
   tag -- unquoted, empty-quoted,
   unterminated or junk-suffixed
   -- no readable precondition,
   inert rather than refused on
   a guess, mirroring api-59.
   One exact quoted tag in any
   If-Schedule-Tag-Match field
   is refused on any method;
   duplicates combine (RFC 9110
   5.3), so a later invalid
   field cancels nothing.
   Exact case-insensitive name
   match, so lookalikes
   (If-Schedule-Tag-Matchs,
   X-If-Schedule-Tag-Match,
   Schedule-Reply) and body
   lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_IF_SCHEDULE_TAG_MATCH_API60_H
#define TEAMCHAT_API_IF_SCHEDULE_TAG_MATCH_API60_H
#include <stddef.h>
/* 1 if buf[0..len) declares an
   If-Schedule-Tag-Match this
   origin cannot honour (400).
   Absent, empty or invalid tag
   is 0. Header block end by
   byte scan (CRLFCRLF or LFLF).
   NULL with len>0 is bad; NULL
   or empty buf is 0. */
int tc_api_if_schedule_tag_match_bad_api60(
    const char *buf, size_t len);
#endif
