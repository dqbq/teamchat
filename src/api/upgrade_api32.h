/* api module: judge the declared Upgrade
   request field (api-32), the protocol-
   upgrade declaration no earlier arm
   judged, after api-31 Trailer. The
   Connection: upgrade token is refused
   by security-29 and the lookalike
   Upgrade-Insecure-Requests field by
   security-23, but the Upgrade field
   itself was not: a client sending
   "Upgrade: h2c" or "Upgrade: websocket"
   asks (RFC 9110 7.8) to switch this
   connection to another protocol, yet
   this origin speaks HTTP/1.x only --
   it never answers 101 and has no
   WebSocket or h2c handler. The
   declaration was silently ignored and
   the request served over HTTP as if
   the switch did not matter, so a
   client (or a proxy honouring the
   field) could believe the connection
   had changed protocol when it had
   not. The truthful answer is 400
   before the handler, and the client
   can resend without the field over
   plain HTTP.

   Allowed shapes, deliberately narrow:
   - no Upgrade field at all (curl,
     agents and the PAGE fetch send
     none);
   - an empty field, which names no
     protocol;
   - a value that is not one valid
     protocol list -- garbage, a quoted
     name, a name with an inner space,
     a parameter, "h2c/", "/1" or
     "h2c/1/2" -- which names no
     readable protocol, so it is inert
     here rather than refused on a
     guess.
   One valid protocol list (RFC 9110
   7.8: "#" list of protocol, each a
   token name with an optional "/"
   token version; empty list elements
   tolerated per the list rule) in any
   Upgrade field is refused, whatever
   protocols it names and on any
   method: duplicate fields combine
   into one list (RFC 9110 5.3), so a
   valid list in any of them declares
   an upgrade. The field name match is
   exact and case-insensitive, so a
   lookalike field is inert, as is an
   Upgrade line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges
   header bytes it is handed. Speaking
   an upgraded protocol is not in this
   slice. */
#ifndef TEAMCHAT_API_UPGRADE_API32_H
#define TEAMCHAT_API_UPGRADE_API32_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares an Upgrade protocol list
   this origin cannot switch to and
   must refuse 400. Absent, empty or
   not-a-valid-protocol-list fields
   are 0. len need not be
   NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first). NULL
   with len>0 is bad (unverifiable);
   NULL/empty buf is 0 (the
   request-line guard refuses an empty
   read first). */
int tc_api_upgrade_bad_api32(
    const char *buf, size_t len);

#endif
