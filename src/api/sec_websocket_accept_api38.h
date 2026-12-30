/* api module: judge the declared
   Sec-WebSocket-Accept request
   field (api-38), the WebSocket
   handshake proof no earlier arm
   judged, after api-37
   Sec-WebSocket-Extensions. The
   Upgrade field is refused by
   api-32, a valid handshake nonce
   by api-34, a declared version
   by api-35, a subprotocol list
   by api-36 and an extension list
   by api-37, but the accept proof
   itself was not: Sec-WebSocket-
   Accept (RFC 6455 4.2.2) is a
   response-only field, the base64
   SHA-1 proof a server sends in
   its 101 handshake to show it
   read the client's nonce. A
   client sending a valid one in a
   request is replaying or forging
   that proof, or a proxy has
   reflected a handshake response
   back at this origin, yet it was
   silently ignored and the
   request served over plain HTTP
   as if a handshake had been
   accepted. This origin speaks
   HTTP/1.x only -- it never
   answers 101 and has no
   WebSocket handler. The truthful
   answer is 400 before the
   handler, and the client can
   resend without the field over
   plain HTTP.

   Allowed shapes, deliberately
   narrow:
   - no Sec-WebSocket-Accept field
     at all (curl, agents and the
     PAGE fetch send none; only a
     server inside a WebSocket
     handshake sends it, in a
     response);
   - an empty field, which carries
     no proof;
   - a value that is not exactly
     one valid accept proof --
     garbage, a wrong length,
     missing or extra padding, a
     non-base64 byte, a final data
     character carrying non-zero
     pad bits, or two proofs in
     one field -- which names no
     readable proof, so it is
     inert here rather than refused
     on a guess.
   One valid proof (28 base64
   characters ending in a single
   "=", the final data character
   encoding only its top four
   bits, exactly the encoding of
   the 20-byte SHA-1) in any
   Sec-WebSocket-Accept field is
   refused, whatever proof it
   carries and on any method:
   duplicate fields combine
   (RFC 9110 5.3), so a valid
   proof in any of them declares
   an accepted handshake. The
   field name match is exact and
   case-insensitive, so a lookalike
   field (Sec-WebSocket-Key and
   Sec-WebSocket-Accept2 included)
   is inert, as is a line inside
   a body.

   Pure: no socket, no SQL, no env,
   no allocation. Routes stay in
   the entry point; this module
   only judges header bytes it is
   handed. Speaking WebSocket is
   not in this slice. */
#ifndef TEAMCHAT_API_SEC_WEBSOCKET_ACCEPT_API38_H
#define TEAMCHAT_API_SEC_WEBSOCKET_ACCEPT_API38_H
#include <stddef.h>

/* 1 if the header block in
   buf[0..len) declares a
   Sec-WebSocket-Accept proof this
   origin never issued in a 101
   handshake and must refuse 400.
   Absent, empty or
   not-a-valid-20-byte-proof fields
   are 0. len need not be
   NUL-terminated; the header block
   end is located by byte scan
   (CRLFCRLF or LFLF, whichever
   ends first). NULL with len>0 is
   bad (unverifiable); NULL/empty
   buf is 0 (the request-line guard
   refuses an empty read first). */
int tc_api_sec_websocket_accept_bad_api38(
    const char *buf, size_t len);

#endif
