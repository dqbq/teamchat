/* api module: judge the declared
   Schedule-Reply request field
   (api-59), after api-58
   Ordering-Type. Schedule-Reply
   (RFC 6638 sec 8.1, CalDAV
   scheduling) tells the origin
   whether removing a scheduling
   object resource ought to send
   a reply scheduling message to
   the Organizer ('T') or not
   ('F'): Schedule-Reply =
   "Schedule-Reply" ":" ("T" |
   "F"). This origin is not
   CalDAV: it has no scheduling
   object resources, no Organizer
   and no scheduling messages to
   send or suppress, so a client
   sending a valid Schedule-Reply
   was silently served as if its
   scheduling choice had been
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
   mirroring api-58.
   One exact T or F (case-
   insensitive) in any Schedule-
   Reply field is refused on any
   method; duplicates combine
   (RFC 9110 5.3), so a later
   invalid field cancels nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Schedule-Replys,
   X-Schedule-Reply,
   Ordering-Type) and body lines
   are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_SCHEDULE_REPLY_API59_H
#define TEAMCHAT_API_SCHEDULE_REPLY_API59_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Schedule-Reply this origin
   cannot honour (400). Absent,
   empty or invalid Schedule-
   Reply is 0. Header block end
   by byte scan (CRLFCRLF or
   LFLF). NULL with len>0 is bad;
   NULL or empty buf is 0. */
int tc_api_schedule_reply_bad_api59(
    const char *buf, size_t len);
#endif
