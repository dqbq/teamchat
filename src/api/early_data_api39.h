/* api module: judge the declared
   Early-Data request field
   (api-39), the replayable-early-
   data signal no earlier arm
   judged, after api-38
   Sec-WebSocket-Accept. The
   WebSocket handshake fields are
   refused by api-32 and api-34
   through api-38, but Early-Data
   was not: Early-Data (RFC 8470)
   is the field an intermediary
   adds, with the sole defined
   value "1", when it forwards a
   request that arrived in TLS 1.3
   0-RTT early data, to warn the
   origin that the request may be
   a replay of one already sent.
   This origin terminates no TLS,
   accepts no early data and has
   no replay defence: a POST it
   serves lands a message, so a
   replayed POST lands it twice.
   Yet a declared "1" was silently
   ignored and the request served
   as if it could not be a replay.
   The truthful answer is 400
   before the handler, and the
   client can resend after the
   handshake completes, when the
   request is no longer early
   data, without the field.

   Allowed shapes, deliberately
   narrow:
   - no Early-Data field at all
     (curl, agents and the PAGE
     fetch send none; only an
     intermediary forwarding
     0-RTT data adds it);
   - an empty field, which
     declares no early data;
   - a value that is not exactly
     the one defined value "1" --
     "0", garbage, "01", "1, 0" or
     "true" -- which names no
     readable early-data signal,
     so it is inert here rather
     than refused on a guess.
   The value "1" (OWS around it
   aside) in any Early-Data field
   is refused, on any method:
   duplicate fields combine
   (RFC 9110 5.3), so a "1" in
   any of them declares a
   possibly replayed request, and
   a later unreadable value does
   not cancel it. The field name
   match is exact and
   case-insensitive, so a lookalike
   field (Early-Data2 and
   X-Early-Data included) is
   inert, as is a line inside a
   body.

   Pure: no socket, no SQL, no env,
   no allocation. Routes stay in
   the entry point; this module
   only judges header bytes it is
   handed. Accepting early data
   is not in this slice. */
#ifndef TEAMCHAT_API_EARLY_DATA_API39_H
#define TEAMCHAT_API_EARLY_DATA_API39_H
#include <stddef.h>

/* 1 if the header block in
   buf[0..len) declares Early-Data
   "1", a possibly replayed 0-RTT
   request this origin never
   accepted as early data and must
   refuse 400. Absent, empty or
   not-exactly-"1" fields are 0.
   len need not be NUL-terminated;
   the header block end is located
   by byte scan (CRLFCRLF or LFLF,
   whichever ends first). NULL
   with len>0 is bad
   (unverifiable); NULL/empty buf
   is 0 (the request-line guard
   refuses an empty read first). */
int tc_api_early_data_bad_api39(
    const char *buf, size_t len);

#endif
