/* x_authentik_username_security60:
   refuse a valid
   X-Authentik-Username
   claim at the HTTP boundary
   (security-60). Pure logic, no
   I/O, no allocation, mirroring
   x_forwarded_subject_
   security59 and
   x_forwarded_preferred_
   username_security52.

   Why: X-Authentik-Username is
   the authenticated principal an
   authentik forward-auth outpost
   stamps on the request it passes
   to the app behind it, beside
   its X-Authentik-Groups/-Email/
   -Name/-Uid/-Jwt stamps. The
   forwarded stamps judged so far
   -- X-Forwarded-User (41),
   X-Forwarded-Email (44),
   X-Forwarded-Groups (45),
   X-Forwarded-Preferred-
   Username (52), X-Forwarded-Name
   (55), X-Forwarded-Roles (56),
   X-Forwarded-Access-Token (57),
   X-Forwarded-Id-Token (58) and
   X-Forwarded-Subject (59), plus
   the X-Auth-Request-* (46-51)
   and Remote-* (42/43/53/54)
   families -- do not cover it:
   an app fronted by authentik
   keys ownership and audit rows
   on this username, so a forged
   one is a forged account even
   when every display field beside
   it is honest. This origin has
   no authentik outpost and no
   sessions: identity here is the
   agent form field, owner proof
   is the owner-token form field,
   and the tunnels in front stamp
   only forwarded-for,
   forwarded-proto and
   forwarded-host, never an
   authentik username. No legal
   client sends this field itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable username
   claims an authenticated
   principal it did not prove, or
   probes whether this handler, or
   a layer in front, trusts the
   claim. Silently accepting would
   land a post under a forged
   principal and teach clients the
   field is safe to send here; the
   refusal answer is a fixed
   string and never echoes the
   value.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would refuse
   the owner's own posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain username -- 1..150 bytes
   (the authentik/Django username
   bound) of letters, digits,
   '.', '_', '-' and '+' with at
   most one inner '@' between
   alphanumeric neighbours,
   starting and ending
   alphanumeric, never a doubled
   dot -- is a positive claim and
   is refused. That covers the
   shapes real outposts stamp:
   plain logins and email-shaped
   usernames. Absent, empty, or a
   value that is not exactly that
   shape (spaces, comma or ';'
   lists, quoted forms, slash,
   pipe, colon or bracket forms,
   a second '@', a leading or
   trailing separator) carries no
   readable username claim, so it
   stays inert rather than refused
   on a guess. Duplicates combine:
   any one valid username among
   the fields is refused, a junk
   sibling does not cancel it.
   The exact name only matches,
   so lookalikes
   (X-Authentik-Usernames,
   X-Authentik-Username-Extra,
   X-X-Authentik-Username) and
   the sibling authentik and
   forwarded identity fields stay
   inert here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Authentik-Username: <name>"
   line inside a posted body is
   inert. Wired on known routes
   with a 400 refusal; unknown
   routes keep their 404. Forged-
   claim refusal only -- a direct
   non-browser client sends no
   field and can still claim any
   unreserved name, so exact-name
   "you" impersonation remains
   token-dependent and unsolved
   here. */
#ifndef TC_SECURITY_X_AUTHENTIK_USERNAME_SECURITY60_H
#define TC_SECURITY_X_AUTHENTIK_USERNAME_SECURITY60_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Authentik-Username
   field whose value is exactly
   one plain username.
   Absent, empty or invalid-shaped
   is 0. len is the whole received
   request, need not be
   NUL-terminated; the header
   block end is located by byte
   scan (CRLFCRLF or LFLF,
   whichever ends first), and with
   no terminator the whole buffer
   is treated as header block.
   NULL with len>0 is bad
   (unverifiable); NULL/empty is
   0 (request_line refuses an
   empty read first). */
int tc_security60_x_authentik_username_bad(
    const char *buf, size_t len);

#endif
