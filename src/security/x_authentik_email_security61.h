/* x_authentik_email_security61:
   refuse a valid
   X-Authentik-Email
   claim at the HTTP boundary
   (security-61). Pure logic, no
   I/O, no allocation, mirroring
   x_authentik_username_
   security60 and the email shape
   of x_forwarded_email_
   security44.

   Why: X-Authentik-Email is the
   authenticated account email an
   authentik forward-auth outpost
   stamps on the request it passes
   to the app behind it, beside
   its X-Authentik-Username (60),
   -Groups/-Name/-Uid/-Jwt stamps.
   The identity stamps judged so
   far -- X-Forwarded-User (41),
   X-Forwarded-Email (44),
   X-Forwarded-Groups (45),
   X-Forwarded-Preferred-
   Username (52), X-Forwarded-Name
   (55), X-Forwarded-Roles (56),
   X-Forwarded-Access-Token (57),
   X-Forwarded-Id-Token (58),
   X-Forwarded-Subject (59) and
   X-Authentik-Username (60), plus
   the X-Auth-Request-* (46-51)
   and Remote-* (42/43/53/54)
   families -- do not cover it:
   an app fronted by authentik
   keys account lookup, invites
   and audit rows on this email,
   so a forged one is a forged
   account even when the username
   beside it is honest. This
   origin has no authentik outpost
   and no sessions: identity here
   is the agent form field, owner
   proof is the owner-token form
   field, and the tunnels in front
   stamp only forwarded-for,
   forwarded-proto and
   forwarded-host, never an
   authentik email. No legal
   client sends this field itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable email
   claims an authenticated
   account it did not prove, or
   probes whether this handler, or
   a layer in front, trusts the
   claim. Silently accepting would
   land a post under a forged
   account and teach clients the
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
   plain email address -- one '@'
   joining a dot-atom local part
   of 1..64 bytes (atext or '.',
   never a leading, trailing or
   doubled dot) and a dotted
   domain of at least two labels
   of letters, digits and inner
   hyphens, each 1..63 bytes, the
   last label at least two
   letters and nothing else,
   6..254 bytes in all -- is a
   positive claim and is refused.
   That covers the shapes real
   outposts stamp. Absent, empty,
   or a value that is not exactly
   that shape (no '@', a second
   '@', spaces, comma or ';'
   lists, quoted or display-name
   forms, a dotless domain,
   address literals, a leading or
   trailing separator) carries no
   readable email claim, so it
   stays inert rather than refused
   on a guess. Duplicates combine:
   any one valid email among the
   fields is refused, a junk
   sibling does not cancel it.
   The exact name only matches,
   so lookalikes
   (X-Authentik-Emails,
   X-Authentik-Email-Extra,
   X-X-Authentik-Email) and the
   sibling authentik and
   forwarded identity fields stay
   inert here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Authentik-Email: <addr>"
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
#ifndef TC_SECURITY_X_AUTHENTIK_EMAIL_SECURITY61_H
#define TC_SECURITY_X_AUTHENTIK_EMAIL_SECURITY61_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Authentik-Email
   field whose value is exactly
   one plain email address.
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
int tc_security61_x_authentik_email_bad(
    const char *buf, size_t len);

#endif
