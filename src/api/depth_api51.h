/* api module: judge the declared
   Depth request field (api-51),
   after api-50 Lock-Token.
   Depth (RFC 4918 WebDAV)
   scopes how deep an operation
   on a collection recurses:
   'Depth: 0' the resource only,
   'Depth: 1' it and its
   immediate members, 'Depth:
   infinity' the whole tree.
   This origin is not WebDAV: it
   has no collections and no
   recursive COPY, MOVE, DELETE
   or PROPFIND, so a client
   sending 'Depth: infinity' was
   silently served as if its
   recursion scope had been
   honoured. The truthful answer
   is 400 before the handler;
   resend without the field. No
   browser or proxy stamps it:
   ngrok adds forwarded-host
   fields, never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one RFC 4918 depth
   -- 2, 01, 1,noroot, a quoted
   or junk-suffixed token -- no
   readable depth, inert rather
   than refused on a guess,
   mirroring api-50.
   One exact depth (0, 1 or
   infinity, case-insensitive)
   in any Depth field is refused
   on any method; duplicates
   combine (RFC 9110 5.3), so a
   later invalid field cancels
   nothing.
   Exact case-insensitive name
   match, so lookalikes (Depth2,
   X-Depth, Lock-Token) and body
   lines are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_DEPTH_API51_H
#define TEAMCHAT_API_DEPTH_API51_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Depth this origin cannot
   honour (400). Absent, empty
   or invalid depth is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_depth_bad_api51(
    const char *buf, size_t len);
#endif
