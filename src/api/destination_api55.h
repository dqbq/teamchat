/* api module: judge the declared
   Destination request field
   (api-55), after api-54
   Overwrite. Destination (RFC
   4918 WebDAV) tells COPY/MOVE
   the absolute-URI the resource
   is to be copied or moved to:
   'Destination: http://host/x'.
   This origin is not WebDAV: it
   has no collections, no
   COPY/MOVE and no resource to
   relocate, so a client sending
   a valid Destination was
   silently served as if its
   relocation had happened. The
   truthful answer is 400 before
   the handler; resend without
   the field. No browser or
   proxy stamps it: ngrok adds
   forwarded-host fields, never
   this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one absolute-URI --
   a relative path, a bare word,
   a quoted or angle-bracketed
   URI, a fragment-bearing URI
   or junk after the URI -- no
   readable instruction, inert
   rather than refused on a
   guess, mirroring api-54.
   One exact absolute-URI in any
   Destination field is refused
   on any method; duplicates
   combine (RFC 9110 5.3), so a
   later invalid field cancels
   nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Destination2, X-Destination,
   Overwrite) and body lines are
   inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_DESTINATION_API55_H
#define TEAMCHAT_API_DESTINATION_API55_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Destination this origin
   cannot honour (400). Absent,
   empty or invalid Destination
   is 0. Header block end by
   byte scan (CRLFCRLF or LFLF).
   NULL with len>0 is bad; NULL
   or empty buf is 0. */
int tc_api_destination_bad_api55(
    const char *buf, size_t len);
#endif
