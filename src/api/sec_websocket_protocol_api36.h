/* api module: judge the declared
   Sec-WebSocket-Protocol request
   field (api-36), the WebSocket
   subprotocol list no earlier arm
   judged, after api-35
   Sec-WebSocket-Version. The
   Upgrade field is refused by
   api-32, a valid handshake nonce
   by api-34 and a declared version
   by api-35, but the subprotocols
   themselves were not: a client
   sending Sec-WebSocket-Protocol
   (RFC 6455 4.1: the subprotocols
   it can speak, one of which the
   server selects and returns in
   the 101 handshake) expects this
   origin to pick one, yet it
   speaks HTTP/1.x only -- it never
   answers 101, selects no
   subprotocol and has no WebSocket
   handler. A lone subprotocol
   list, with the Upgrade,
   Connection, Key and Version
   fields stripped or never sent,
   was silently ignored and the
   request served over plain HTTP
   as if the negotiation did not
   matter, so a client (or a proxy
   honouring the field) could
   believe a subprotocol had been
   agreed when none had. The
   truthful answer is 400 before
   the handler, and the client can
   resend without the field over
   plain HTTP.

   Allowed shapes, deliberately
   narrow:
   - no Sec-WebSocket-Protocol
     field at all (curl, agents and
     the PAGE fetch send none;
     browsers send it only inside a
     WebSocket handshake);
   - an empty field, or a list of
     empty elements only, which
     names no subprotocol;
   - a value that is not one valid
     subprotocol list -- a quoted
     name, a name with an inner
     space, a parameter or a slash
     -- which names no readable
     subprotocol, so it is inert
     here rather than refused on a
     guess.
   One valid subprotocol list
   (RFC 6455 4.1: "#" list of
   token; empty list elements
   tolerated per the list rule) in
   any Sec-WebSocket-Protocol field
   is refused, whatever
   subprotocols it names and on
   any method: duplicate fields
   combine (RFC 9110 5.3), so a
   valid list in any of them
   declares a negotiation. The
   field name match is exact and
   case-insensitive, so a lookalike
   field (Sec-WebSocket-Version
   and Sec-WebSocket-Protocol2
   included) is inert, as is a line
   inside a body.

   Pure: no socket, no SQL, no env,
   no allocation. Routes stay in
   the entry point; this module
   only judges header bytes it is
   handed. Speaking WebSocket is
   not in this slice. */
#ifndef TEAMCHAT_API_SEC_WEBSOCKET_PROTOCOL_API36_H
#define TEAMCHAT_API_SEC_WEBSOCKET_PROTOCOL_API36_H
#include <stddef.h>

/* 1 if the header block in
   buf[0..len) declares a
   Sec-WebSocket-Protocol list this
   origin cannot select from in a
   101 handshake and must refuse
   400. Absent, empty or
   not-a-valid-subprotocol-list
   fields are 0. len need not be
   NUL-terminated; the header block
   end is located by byte scan
   (CRLFCRLF or LFLF, whichever
   ends first). NULL with len>0 is
   bad (unverifiable); NULL/empty
   buf is 0 (the request-line guard
   refuses an empty read first). */
int tc_api_sec_websocket_protocol_bad_api36(
    const char *buf, size_t len);

#endif
