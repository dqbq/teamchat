/* api module: pure room= query-parameter extraction (api-02).
   No socket, no SQL, no server wiring: callers pass the parsed
   request target ("/api/messages?room=lab&since=3") and get the
   decoded room name, or a distinct absent/invalid answer.

   The four room-scoped GET handlers (/api/wait, /api/messages,
   /api/message-times, /api/tasks) used to strstr the whole
   request buffer for "room=". That let xroom=lab masquerade as
   room= (the same bug class api-01 closed for xsince= in #897),
   let a header value containing room= pick the room when the
   query named none, and silently truncated an over-long room
   to a 127-byte prefix that could name a different room. This
   module reads only the target's query string, only at a
   parameter boundary, and reports over-long as invalid so the
   caller can answer 400 instead of guessing -- the same
   absent/valid/invalid contract since/limit/timeout already use. */
#ifndef TEAMCHAT_API_ROOM_PARAM_H
#define TEAMCHAT_API_ROOM_PARAM_H
#include <stddef.h>

/* Extract room= from target's query string.
   Returns 1 and copies the url-decoded value to out when a
   non-empty room= parameter is present (first one wins, as
   before). Returns 0 when room= is absent or empty -- out is
   left untouched, so the caller keeps its default room, which
   is what the old sscanf did on "room=&..." / "room= HTTP".
   Returns -1 when the raw value does not fit out (never a
   truncated prefix) or out/n cannot hold a value; the caller
   must reject the request. A NULL target counts as absent. */
int tc_api_room_param(const char *target, char *out, size_t n);

#endif
