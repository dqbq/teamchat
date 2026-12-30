/* api module: judge the declared
   Position request field
   (api-57), after api-56 Apply-
   To-Redirect-Ref. Position
   (RFC 3648 WebDAV Ordered
   Collections) tells the origin
   where a new collection member
   is to sit in the collection
   ordering: first, last, or
   before/after a named segment.
   This origin is not WebDAV: it
   has no ordered collections
   and no member ordering to
   set, so a client sending a
   valid Position was silently
   served as if its ordering
   choice had been honoured.
   The truthful answer is 400
   before the handler; resend
   without the field. No browser
   or proxy stamps it: ngrok
   adds forwarded-host fields,
   never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly first, last, or
   before/after plus one RFC
   2396 segment -- middle, first
   junk, a bare before with no
   segment, a segment with a
   slash, space or bad percent
   escape -- no readable
   instruction, inert rather
   than refused on a guess,
   mirroring api-56.
   One exact Position value
   (keywords case-insensitive)
   in any Position field is
   refused on any method;
   duplicates combine (RFC 9110
   5.3), so a later invalid
   field cancels nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Position2, X-Position,
   Ordering-Type) and body
   lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_POSITION_API57_H
#define TEAMCHAT_API_POSITION_API57_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Position this origin cannot
   honour (400). Absent, empty
   or invalid Position is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_position_bad_api57(
    const char *buf, size_t len);
#endif
