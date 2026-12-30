/* api module: judge the declared
   Timeout request field (api-52),
   after api-51 Depth.
   Timeout (RFC 4918 WebDAV)
   asks how long a lock should
   live: 'Timeout: Infinite' or
   'Timeout: Second-600', a list
   of such time types in order
   of preference. This origin is
   not WebDAV: it holds no locks
   and grants no lock lifetime,
   so a client sending 'Timeout:
   Second-600' was silently
   served as if its lock term
   had been honoured. The
   truthful answer is 400 before
   the handler; resend without
   the field. No browser or
   proxy stamps it: ngrok adds
   forwarded-host fields, never
   this. (The wait timeout=
   query parameter is a different
   surface and stays as is.)
   Allowed: no field, an empty
   field, or a value with no
   exact RFC 4918 time type --
   Second-, Second-x, Infinity,
   a quoted or junk-suffixed
   token -- no readable lock
   term, inert rather than
   refused on a guess, mirroring
   api-51.
   One exact time type (Infinite
   or Second- plus digits, case-
   insensitive) in any Timeout
   field, alone or in a comma
   list, is refused on any
   method; duplicates combine
   (RFC 9110 5.3), so a later
   invalid field cancels
   nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Timeout2, X-Timeout, Depth)
   and body lines are inert
   here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_TIMEOUT_API52_H
#define TEAMCHAT_API_TIMEOUT_API52_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Timeout this origin cannot
   honour (400). Absent, empty
   or invalid timeout is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_timeout_bad_api52(
    const char *buf, size_t len);
#endif
