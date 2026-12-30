/* api module: judge the declared
   Lock-Token request field
   (api-50), after api-49
   Delta-Base.
   Lock-Token (RFC 4918 WebDAV)
   carries one Coded-URL naming
   a lock the client holds, so
   the origin can act under that
   lock or remove it on UNLOCK.
   This origin is not WebDAV: it
   takes no locks, holds no lock
   tokens and offers no LOCK or
   UNLOCK, so a client sending
   'Lock-Token:
   <opaquelocktoken:abc>' was
   silently served as if its
   lock had been considered. The
   truthful answer is 400 before
   the handler; resend without
   the field. No browser or proxy
   stamps it: ngrok adds
   forwarded-host fields, never
   this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one valid Coded-URL
   -- no angle brackets, no
   scheme colon, a space inside,
   an empty URI, or junk after
   the closing bracket -- no
   readable lock token, inert
   rather than refused on a
   guess, mirroring api-49.
   One valid Coded-URL (RFC 4918
   10.5: "<" absolute-URI ">",
   scheme then colon then URI
   characters) in any Lock-Token
   field is refused on any
   method; duplicates combine
   (RFC 9110 5.3), so a later
   invalid field cancels nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Lock-Token2, X-Lock-Token,
   Delta-Base) and body lines
   are inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in the
   entry point. */
#ifndef TEAMCHAT_API_LOCK_TOKEN_API50_H
#define TEAMCHAT_API_LOCK_TOKEN_API50_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Lock-Token this origin cannot
   honour (400). Absent, empty
   or invalid Coded-URL is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_lock_token_bad_api50(
    const char *buf, size_t len);
#endif
