/* api module: judge the declared
   Sec-WebSocket-Extensions request
   field (api-37), the WebSocket
   extension list no earlier arm
   judged, after api-36
   Sec-WebSocket-Protocol. The
   Upgrade field is refused by
   api-32, a valid handshake nonce
   by api-34, a declared version
   by api-35 and a subprotocol
   list by api-36, but the
   extensions themselves were not:
   a client sending
   Sec-WebSocket-Extensions
   (RFC 6455 4.1: the extensions
   it can speak, e.g.
   permessage-deflate, which the
   server confirms in the 101
   handshake) expects this origin
   to negotiate one, yet it speaks
   HTTP/1.x only -- it never
   answers 101, confirms no
   extension and has no WebSocket
   handler. A lone extension
   list, with the other handshake
   fields stripped or never sent,
   was silently ignored and the
   request served over plain HTTP
   as if the negotiation did not
   matter, so a client (or a proxy
   honouring the field) could
   believe an extension had been
   agreed when none had. The
   truthful answer is 400 before
   the handler, and the client can
   resend without the field over
   plain HTTP.

   Allowed shapes, deliberately
   narrow:
   - no Sec-WebSocket-Extensions
     field at all (curl, agents and
     the PAGE fetch send none;
     browsers send it only inside a
     WebSocket handshake);
   - an empty field, or a list of
     empty elements only, which
     names no extension;
   - a value that is not one valid
     extension list -- a quoted
     name, a name with an inner
     space, a slash, or a parameter
     without a name -- which names
     no readable extension, so it
     is inert here rather than
     refused on a guess.
   One valid extension list
   (RFC 6455 4.1: "#" list of
   extension, each a token with
   optional ";" parameters whose
   values are tokens or quoted
   strings; empty list elements
   tolerated per the list rule) in
   any Sec-WebSocket-Extensions
   field is refused, whatever
   extensions it names and on any
   method: duplicate fields
   combine (RFC 9110 5.3), so a
   valid list in any of them
   declares a negotiation. The
   field name match is exact and
   case-insensitive, so a lookalike
   field (Sec-WebSocket-Protocol
   and Sec-WebSocket-Extensions2
   included) is inert, as is a line
   inside a body.

   Pure: no socket, no SQL, no env,
   no allocation. Routes stay in
   the entry point; this module
   only judges header bytes it is
   handed. Speaking WebSocket is
   not in this slice. */
#ifndef TEAMCHAT_API_SEC_WEBSOCKET_EXTENSIONS_API37_H
#define TEAMCHAT_API_SEC_WEBSOCKET_EXTENSIONS_API37_H
#include <stddef.h>

/* 1 if the header block in
   buf[0..len) declares a
   Sec-WebSocket-Extensions list
   this origin cannot confirm in a
   101 handshake and must refuse
   400. Absent, empty or
   not-a-valid-extension-list
   fields are 0. len need not be
   NUL-terminated; the header block
   end is located by byte scan
   (CRLFCRLF or LFLF, whichever
   ends first). NULL with len>0 is
   bad (unverifiable); NULL/empty
   buf is 0 (the request-line guard
   refuses an empty read first). */
int tc_api_sec_websocket_extensions_bad_api37(
    const char *buf, size_t len);

#endif
