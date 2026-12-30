/* api module: judge the declared
   CalDAV-Timezones request field
   (api-62), after api-61
   Schedule-Tag. CalDAV-Timezones
   (RFC 7809 sec 7.1, CalDAV time
   zones by reference) tells the
   origin whether VTIMEZONE
   components must be returned in
   iCalendar data ('T') or may be
   omitted for known zones ('F'):
   CalDAV-Timezones = "T" / "F".
   This origin is not CalDAV: it
   returns no iCalendar data and
   no VTIMEZONE components, so a
   client sending a valid choice
   was silently served as if its
   time-zone choice had been
   honoured. The truthful answer
   is 400 before the handler;
   resend without the field. No
   browser or proxy stamps it:
   ngrok adds forwarded-host
   fields, never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly T or F -- true, false,
   yes, 1, TT, a quoted or junk-
   suffixed token -- no readable
   instruction, inert rather
   than refused on a guess,
   mirroring api-59.
   One exact T or F (case-
   insensitive) in any CalDAV-
   Timezones field is refused on
   any method; duplicates combine
   (RFC 9110 5.3), so a later
   invalid field cancels nothing.
   Exact case-insensitive name
   match, so lookalikes
   (CalDAV-Timezone,
   X-CalDAV-Timezones,
   Schedule-Tag) and body lines
   are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_CALDAV_TIMEZONES_API62_H
#define TEAMCHAT_API_CALDAV_TIMEZONES_API62_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   CalDAV-Timezones this origin
   cannot honour (400). Absent,
   empty or invalid choice is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_caldav_timezones_bad_api62(
    const char *buf, size_t len);
#endif
