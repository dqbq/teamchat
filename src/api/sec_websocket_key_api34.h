/* api module: judge the declared
   Sec-WebSocket-Key request field
   (api-34), the WebSocket handshake
   nonce no earlier arm judged, after
   api-33 Want-Content-Digest. The
   Upgrade field is refused by api-32
   and the Connection: upgrade token
   by security-29, but the handshake
   key itself was not: a client
   sending a valid Sec-WebSocket-Key
   (RFC 6455 4.1: the base64 encoding
   of a 16-byte nonce) is opening a
   WebSocket handshake and expects a
   101 with Sec-WebSocket-Accept, yet
   this origin speaks HTTP/1.x only --
   it never answers 101 and has no
   WebSocket handler. A lone key, with
   the Upgrade and Connection fields
   stripped or never sent, was
   silently ignored and the request
   served over plain HTTP as if the
   handshake did not matter, so a
   client (or a proxy honouring the
   field) could believe a WebSocket
   was opening when none was. The
   truthful answer is 400 before the
   handler, and the client can resend
   without the field over plain HTTP.

   Allowed shapes, deliberately narrow:
   - no Sec-WebSocket-Key field at
     all (curl, agents and the PAGE
     fetch send none; browsers send it
     only inside a WebSocket
     handshake);
   - an empty field, which carries no
     nonce;
   - a value that is not exactly one
     valid key -- garbage, a wrong
     length, missing or extra padding,
     a non-base64 byte, a 16-byte
     nonce whose final data character
     carries non-zero pad bits, or
     two keys in one field -- which
     names no readable nonce, so it
     is inert here rather than refused
     on a guess.
   One valid key (24 base64 characters
   ending in "==", the final data
   character encoding only its top
   two bits, exactly the encoding of
   16 bytes) in any Sec-WebSocket-Key
   field is refused, whatever nonce it
   carries and on any method:
   duplicate fields combine
   (RFC 9110 5.3), so a valid key in
   any of them declares a handshake.
   The field name match is exact and
   case-insensitive, so a lookalike
   field (Sec-WebSocket-Version and
   Sec-WebSocket-Key2 included) is
   inert, as is a line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges
   header bytes it is handed. Speaking
   WebSocket is not in this slice. */
#ifndef TEAMCHAT_API_SEC_WEBSOCKET_KEY_API34_H
#define TEAMCHAT_API_SEC_WEBSOCKET_KEY_API34_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares a Sec-WebSocket-Key this
   origin cannot answer with a 101
   handshake and must refuse 400.
   Absent, empty or
   not-a-valid-16-byte-nonce fields
   are 0. len need not be
   NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first). NULL
   with len>0 is bad (unverifiable);
   NULL/empty buf is 0 (the
   request-line guard refuses an empty
   read first). */
int tc_api_sec_websocket_key_bad_api34(
    const char *buf, size_t len);

#endif
