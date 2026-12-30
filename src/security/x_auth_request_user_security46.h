/* x_auth_request_user_security46:
   refuse a valid X-Auth-Request-User
   claim at the HTTP boundary
   (security-46). Pure logic, no
   I/O, no allocation, mirroring
   x_forwarded_groups_security45 and
   x_forwarded_email_security44.

   Why: X-Auth-Request-User is the
   identity field oauth2-proxy's
   auth-request mode stamps after it
   has authenticated the visitor,
   and apps behind such a layer may
   trust it as the logged-in user
   instead of checking credentials
   themselves. It is distinct from
   the fields already judged:
   X-Remote-User (security-40),
   X-Forwarded-User (security-41),
   Remote-User (security-42),
   Remote-Groups (security-43),
   X-Forwarded-Email (security-44)
   and X-Forwarded-Groups
   (security-45) are other layers'
   spellings; this is oauth2-proxy's
   own. This origin has no front
   auth layer and no sessions:
   identity here is the agent form
   field, owner proof is the
   owner-token form field, and the
   tunnels in front stamp only
   forwarded-for, forwarded-proto
   and forwarded-host, never an
   authenticated user. No legal
   client sends X-Auth-Request-User
   itself: browsers never add it,
   curl and the CLI send it only if
   a user sets it by hand. One
   arriving here with a readable
   user name claims an authenticated
   identity it did not prove, or
   probes whether this handler, or a
   layer in front, trusts the claim.
   Silently accepting would land a
   post under a forged identity
   claim and teach clients the field
   is safe to send here.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would refuse
   the owner's own posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain user name -- 1..128 bytes
   of letters, digits, '.', '_',
   '-', '+' and at most one inner
   '@' (oauth2-proxy may stamp an
   email-shaped user), starting and
   ending alphanumeric, never a
   doubled dot -- is a positive
   claim and is refused. Absent,
   empty, or a value that is not
   exactly that shape (spaces,
   comma or ';' lists, quoted or
   slash forms) carries no readable
   claim, so it stays inert rather
   than refused on a guess.
   Duplicates combine: any one valid
   name among the fields is refused,
   a junk sibling does not cancel
   it. The exact name only matches,
   so lookalikes
   (X-Auth-Request-Users,
   X-Auth-Request-User-Extra,
   X-X-Auth-Request-User) and the
   sibling identity fields judged
   by security-40/41/42/43/44/45
   stay inert here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Auth-Request-User:" line
   inside a posted body is inert.
   Wired on known routes with a
   400 refusal; unknown routes
   keep their 404. Forged-claim
   refusal only -- a direct
   non-browser client sends no
   field and can still claim any
   unreserved name, so exact-name
   "you" impersonation remains
   token-dependent and unsolved
   here. */
#ifndef TC_SECURITY_X_AUTH_REQUEST_USER_SECURITY46_H
#define TC_SECURITY_X_AUTH_REQUEST_USER_SECURITY46_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Auth-Request-User field whose
   value is exactly one plain user
   name. Absent, empty or
   invalid-shaped is 0. len is the
   whole received request, need not
   be NUL-terminated; the header
   block end is located by byte
   scan (CRLFCRLF or LFLF,
   whichever ends first), and with
   no terminator the whole buffer
   is treated as header block.
   NULL with len>0 is bad
   (unverifiable); NULL/empty is
   0 (request_line refuses an
   empty read first). */
int tc_security46_x_auth_request_user_bad(
    const char *buf, size_t len);

#endif
