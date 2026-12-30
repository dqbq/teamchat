/* api module: room-name shape + boundary text canonicalisation
   (api-06). Both helpers lived as statics in teamserver.c, the
   last pure API-boundary rules still owned by the entry point
   while form/pagination/wait/room-param/id-parse each moved to
   src/api. One module owns them now; behaviour is unchanged for
   every existing caller.
   Pure: no SQL, no socket, no env; callers pass values in and
   own the verdict wording and the fallback room. */
#ifndef TEAMCHAT_API_ROOM_NAME_H
#define TEAMCHAT_API_ROOM_NAME_H

/* Plain-text API is line-oriented: a control byte stored in a
   room, agent or body would let one post forge extra message
   lines. Rewrite every byte below 0x20 and 0x7f to a space, in
   place; printable ASCII and UTF-8 bytes (>= 0x80) are preserved
   exactly, so Bangla text crosses the boundary untouched.
   NULL is a no-op (the old static dereferenced it; no caller
   passed NULL, so this only removes a crash shape). */
void tc_api_canonicalize_text(char *s);

/* Room-name shape for the configured default room, which is
   substituted into the page verbatim: 1..63 bytes of
   [A-Za-z0-9_-] and nothing else, so a quote, slash, space or
   control byte can never break out of the page context it lands
   in. Returns 1 when valid, 0 for NULL, empty, over-long, or
   any byte outside the set (UTF-8 names included: the page
   default has always been ASCII-only). A leading '-' or '_' is
   accepted, matching the pre-extraction static. This guards the
   page default only; it does not restrict rooms created through
   the CLI or the post endpoint. */
int tc_api_valid_room_name(const char *s);

#endif
