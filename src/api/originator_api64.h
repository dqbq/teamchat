/* api module: judge the declared
   Originator request field
   (api-64), after api-63 Brief.
   Originator is the widely
   implemented CalDAV scheduling
   extension field naming the
   sender's calendar user address
   on a scheduling message, as
   one mailto URI:
   Originator: mailto:a@b.example
   This origin is not CalDAV: it
   holds no calendars, sends no
   scheduling messages and reads
   no iCalendar data, so a client
   declaring an originator was
   silently served as if its
   scheduling message had been
   taken from that sender. The
   truthful answer is 400 before
   the handler; resend without
   the field. No browser or proxy
   stamps it: ngrok adds
   forwarded-host fields, never
   this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one mailto address --
   a bare address, a quoted or
   angle-bracketed address, a
   comma list, junk after the
   address -- no readable
   instruction, inert rather
   than refused on a guess,
   mirroring api-63.
   One exact mailto address in
   any Originator field is
   refused on any method;
   duplicates combine (RFC 9110
   5.3), so a later invalid
   field cancels nothing.
   Exact case-insensitive name
   match, so lookalikes (Origin,
   Originators, X-Originator,
   Brief) and body lines are
   inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_ORIGINATOR_API64_H
#define TEAMCHAT_API_ORIGINATOR_API64_H
#include <stddef.h>
/* 1 if buf[0..len) declares an
   Originator this origin cannot
   honour (400). Absent, empty
   or invalid address is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_originator_bad_api64(
    const char *buf, size_t len);
#endif
