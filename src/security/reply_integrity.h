/* security/reply_integrity: reply_to must stay inside its room.
   A reply link is rendered as ">parent" in the room it was posted
   to, so a target in another room (or one that does not exist)
   leaks the existence/id of a message from an isolated room and
   threads this room's history onto a foreign parent. The check
   lives here so every write path (CLI, HTTP, public API) shares
   one truth through core tc_post, instead of each caller
   re-deciding. This says nothing about who the poster is:
   owner-token/impersonation is a separate, unsolved slice. */
#ifndef TC_SECURITY_REPLY_INTEGRITY_H
#define TC_SECURITY_REPLY_INTEGRITY_H

#include <sqlite3.h>

/* 1 if reply_to is a legitimate parent for a message posted to
   room_id: 0 (not a reply) is always legitimate; a positive id
   is legitimate only when that message exists in the same room.
   Negative ids, a non-positive room, and a NULL db are not. */
int tc_security_reply_valid(sqlite3 *db, long room_id, long reply_to);

/* The reply_to value safe to store: reply_to itself when valid,
   else 0. Neutralising (not rejecting the post) keeps the
   message body while dropping the cross-room/dangling link, so
   a forged parent cannot lose or redirect the poster's text. */
long tc_security_reply_sanitise(sqlite3 *db, long room_id, long reply_to);

/* Strict text -> reply_to parse for the write boundaries (HTTP
   form field, CLI @id): digits only, no sign/space/junk suffix,
   overflow-safe. atol accepted "123junk" as parent 123 and its
   overflow is undefined, so a malformed pointer could still
   thread onto a real message. Returns 1 and sets *out on a
   well-formed id (empty string is the absent field: 0); returns
   0 and sets *out to 0 on anything else, so callers neutralise
   the link exactly as tc_security_reply_sanitise does. Leading
   zeros are harmless and accepted. NULL out returns 0. */
int tc_security_reply_parse(const char *s, long *out);

#endif
