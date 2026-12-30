/* x_authentik_uid_
   security63: refuse a valid
   X-Authentik-Uid claim at
   the HTTP boundary
   (security-63). Pure logic, no
   I/O, no allocation, mirroring
   x_authentik_groups_
   security62.

   Why: X-Authentik-Uid is
   the stable user id an
   authentik forward-auth
   outpost stamps on the
   request it passes to the
   app behind it, beside its
   X-Authentik-Username (60),
   -Email (61) and -Groups
   (62) stamps and its
   -Name/-Jwt stamps. The
   identity stamps judged so
   far -- X-Forwarded-User
   (41), X-Forwarded-Email
   (44), X-Forwarded-Groups
   (45), X-Forwarded-
   Preferred-Username (52),
   X-Forwarded-Name (55),
   X-Forwarded-Roles (56),
   X-Forwarded-Access-Token
   (57), X-Forwarded-Id-Token
   (58), X-Forwarded-Subject
   (59), X-Authentik-Username
   (60), X-Authentik-Email
   (61) and X-Authentik-
   Groups (62), plus the
   X-Auth-Request-* (46-51)
   and Remote-* (42/43/53/54)
   families -- do not cover
   it: an app fronted by
   authentik keys accounts,
   ownership and audit rows
   to this id instead of
   checking identity itself,
   so a forged uid is a
   forged principal even when
   the username, email and
   groups beside it are
   honest. This origin has
   no authentik outpost, no
   sessions and no user ids
   at all: identity here is
   the agent form field,
   owner proof is the
   owner-token form field,
   and the tunnels in front
   stamp only forwarded-for,
   forwarded-proto and
   forwarded-host, never an
   authentik uid. No legal
   client sends this field
   itself: browsers never
   add it, curl and the CLI
   send it only if a user
   sets it by hand. One
   arriving here with a
   readable uid claims an
   identity it did not prove,
   or probes whether this
   handler, or a layer in
   front, authorises by the
   claimed id. Silently
   accepting would land a
   post under a forged
   identity claim and teach
   clients the field is safe
   to send here; the refusal
   answer is a fixed string
   and never echoes the
   value. X-Forwarded-For/
   -Proto/-Host are
   deliberately not refused
   this way: the ngrok
   tunnels stamp them on
   every request, so refusing
   them would refuse the
   owner's own posts.

   Judged shape: a field
   whose trimmed value is
   exactly one plain uid --
   1..64 bytes of letters,
   digits, '.', '_' and
   inner '-', starting and
   ending alphanumeric, never
   a doubled dot -- is a
   positive claim and is
   refused. That covers the
   shapes real outposts
   stamp: UUIDs, numeric ids
   and plain account ids.
   Absent, empty, or a value
   that is not exactly that
   shape (spaces, comma or
   ';' lists, '@' or quoted
   forms, a leading or
   trailing separator)
   carries no readable uid
   claim, so it stays inert
   rather than refused on a
   guess. Duplicates combine:
   any one valid uid among
   the fields is refused, a
   junk sibling does not
   cancel it. The exact name
   only matches, so
   lookalikes
   (X-Authentik-Uids,
   X-Authentik-Uid-Extra,
   X-X-Authentik-Uid) and the
   sibling authentik and
   forwarded identity fields
   stay inert here.

   Header block only: the
   blank line ends it and
   the body is never scanned,
   so an "X-Authentik-Uid:
   <id>" line inside a
   posted body is inert.
   Wired on known routes
   with a 400 refusal;
   unknown routes keep their
   404. Forged-claim refusal
   only -- a direct
   non-browser client sends
   no field and can still
   claim any unreserved
   name, so exact-name "you"
   impersonation remains
   token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_X_AUTHENTIK_UID_SECURITY63_H
#define TC_SECURITY_X_AUTHENTIK_UID_SECURITY63_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Authentik-Uid field
   whose value is exactly
   one plain uid. Absent,
   empty or invalid-shaped
   is 0. len is the whole
   received request, need
   not be NUL-terminated;
   the header block end is
   located by byte scan
   (CRLFCRLF or LFLF,
   whichever ends first),
   and with no terminator
   the whole buffer is
   treated as header block.
   NULL with len>0 is bad
   (unverifiable);
   NULL/empty is 0
   (request_line refuses an
   empty read first). */
int tc_security63_x_authentik_uid_bad(
    const char *buf, size_t len);

#endif
