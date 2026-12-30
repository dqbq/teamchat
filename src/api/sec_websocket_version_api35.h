/* api module: judge the declared
   Sec-WebSocket-Version request
   field (api-35), the WebSocket
   handshake version no earlier arm
   judged, after api-34
   Sec-WebSocket-Key. The Upgrade
   field is refused by api-32, the
   Connection: upgrade token by
   security-29 and a valid handshake
   nonce by api-34, but the declared
   protocol version itself was not:
   a client sending
   Sec-WebSocket-Version (RFC 6455
   4.1: the version of the WebSocket
   protocol it speaks, 13 today) is
   opening a WebSocket handshake and
   expects a 101 switch, yet this
   origin speaks HTTP/1.x only -- it
   never answers 101 and has no
   WebSocket handler. A lone version
   field, with the Upgrade,
   Connection and Key fields
   stripped or never sent, was
   silently ignored and the request
   served over plain HTTP as if the
   handshake did not matter, so a
   client (or a proxy honouring the
   field) could believe a WebSocket
   was opening when none was. The
   truthful answer is 400 before the
   handler, and the client can
   resend without the field over
   plain HTTP.

   Allowed shapes, deliberately
   narrow:
   - no Sec-WebSocket-Version field
     at all (curl, agents and the
     PAGE fetch send none; browsers
     send it only inside a WebSocket
     handshake);
   - an empty field, which declares
     no version;
   - a value that is not exactly
     one decimal version number --
     garbage, a sign, a fraction, a
     list, or digits mixed with
     other bytes -- which names no
     readable version, so it is
     inert here rather than refused
     on a guess.
   One decimal version number in
   any Sec-WebSocket-Version field
   is refused, whatever version it
   declares (13, an earlier draft
   version, or a future one this
   origin cannot speak either) and
   on any method: duplicate fields
   combine (RFC 9110 5.3), so a
   readable version in any of them
   declares a handshake. The field
   name match is exact and
   case-insensitive, so a lookalike
   field (Sec-WebSocket-Key and
   Sec-WebSocket-Version2
   included) is inert, as is a line
   inside a body.

   Pure: no socket, no SQL, no env,
   no allocation. Routes stay in
   the entry point; this module
   only judges header bytes it is
   handed. Speaking WebSocket is
   not in this slice. */
#ifndef TEAMCHAT_API_SEC_WEBSOCKET_VERSION_API35_H
#define TEAMCHAT_API_SEC_WEBSOCKET_VERSION_API35_H
#include <stddef.h>

/* 1 if the header block in
   buf[0..len) declares a
   Sec-WebSocket-Version this
   origin cannot answer with a 101
   handshake and must refuse 400.
   Absent, empty or
   not-one-decimal-version fields
   are 0. len need not be
   NUL-terminated; the header block
   end is located by byte scan
   (CRLFCRLF or LFLF, whichever
   ends first). NULL with len>0 is
   bad (unverifiable); NULL/empty
   buf is 0 (the request-line guard
   refuses an empty read first). */
int tc_api_sec_websocket_version_bad_api35(
    const char *buf, size_t len);

#endif
