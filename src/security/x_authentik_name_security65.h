/* x_authentik_name_
   security65: refuse a valid
   X-Authentik-Name claim at
   the HTTP boundary
   (security-65). Pure logic, no
   I/O, no allocation, mirroring
   x_authentik_jwt_
   security64 and
   x_forwarded_name_
   security55.

   Why: X-Authentik-Name is
   the display name an
   authentik forward-auth
   outpost stamps on the
   request it passes to the
   app behind it, beside its
   X-Authentik-Username
   (60), -Email (61), -Groups
   (62), -Uid (63) and -Jwt
   (64) stamps. The identity
   stamps judged so far --
   X-Forwarded-User (41),
   X-Forwarded-Email (44),
   X-Forwarded-Groups (45),
   X-Forwarded-Preferred-
   Username (52), X-Forwarded-
   Name (55), X-Forwarded-
   Roles (56), X-Forwarded-
   Access-Token (57),
   X-Forwarded-Id-Token
   (58), X-Forwarded-Subject
   (59), X-Authentik-
   Username (60), X-Authentik-
   Email (61), X-Authentik-
   Groups (62), X-Authentik-
   Uid (63) and X-Authentik-
   Jwt (64), plus the
   X-Auth-Request-* (46-51)
   and Remote-* (42/43/53/54)
   families -- do not cover
   it: an app fronted by
   authentik may trust this
   name as the logged-in
   person's name for display,
   audit or owner checks, so
   a forged one is a forged
   identity even when the
   username beside it is
   honest. This origin has
   no authentik outpost, no
   sessions and no display-
   name identity at all:
   identity here is the
   agent form field, owner
   proof is the owner-token
   form field, and the
   tunnels in front stamp
   only forwarded-for,
   forwarded-proto and
   forwarded-host, never an
   authentik name. No legal
   client sends this field
   itself: browsers never
   add it, curl and the CLI
   send it only if a user
   sets it by hand. One
   arriving here with a
   readable display name
   claims an identity it did
   not prove, or probes
   whether this handler, or
   a layer in front,
   authorises by the claimed
   name. Silently accepting
   would land a post under a
   forged identity claim and
   teach clients the field
   is safe to send here; the
   refusal answer is a fixed
   string and never echoes
   the value. X-Forwarded-
   For/-Proto/-Host are
   deliberately not refused
   this way: the ngrok
   tunnels stamp them on
   every request, so
   refusing them would
   refuse the owner's own
   posts.

   Judged shape: a field
   whose trimmed value is
   exactly one plain display
   name -- 1..128 bytes of
   letter words (ASCII or
   UTF-8 bytes) separated by
   single spaces, with
   hyphen, apostrophe or
   period only between
   letters (period may also
   end a word or the name,
   as in initials) -- is a
   positive claim and is
   refused. That covers the
   shape real outposts
   stamp. Absent, empty, or
   a value that is not
   exactly that shape
   (digits, '@', underscores,
   doubled spaces, quoted,
   comma or ';' lists, slash,
   pipe, colon or bracket
   forms, leading or
   trailing punctuation)
   carries no readable
   display-name claim, so it
   stays inert rather than
   refused on a guess.
   Duplicates combine: any
   one valid name among the
   fields is refused, a junk
   sibling does not cancel
   it. The exact name only
   matches, so lookalikes
   (X-Authentik-Names,
   X-Authentik-Name-Extra,
   X-X-Authentik-Name) and
   the sibling authentik
   meta and forwarded
   identity fields stay
   inert here.

   Header block only: the
   blank line ends it and
   the body is never
   scanned, so an
   "X-Authentik-Name: <name>"
   line inside a posted
   body is inert. Wired on
   known routes with a 400
   refusal; unknown routes
   keep their 404. Forged-
   claim refusal only -- a
   direct non-browser
   client sends no field
   and can still claim any
   unreserved name, so
   exact-name "you"
   impersonation remains
   token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_X_AUTHENTIK_NAME_SECURITY65_H
#define TC_SECURITY_X_AUTHENTIK_NAME_SECURITY65_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Authentik-Name field
   whose value is exactly
   one plain display name.
   Absent, empty or
   invalid-shaped is 0. len
   is the whole received
   request, need not be
   NUL-terminated; the
   header block end is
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
int tc_security65_x_authentik_name_bad(
    const char *buf, size_t len);

#endif
