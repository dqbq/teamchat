/* x_auth_request_email_security47:
   refuse a valid X-Auth-Request-Email
   claim at the HTTP boundary
   (security-47). Pure logic, no
   I/O, no allocation, mirroring
   x_auth_request_user_security46 and
   x_forwarded_email_security44.

   Why: X-Auth-Request-Email is the
   email field oauth2-proxy's
   auth-request mode stamps beside
   X-Auth-Request-User (security-46)
   after it has authenticated the
   visitor, and apps behind such a
   layer may trust it as the
   logged-in account, for owner
   checks or account recovery. It
   is distinct from the fields
   already judged: X-Remote-User
   (security-40), X-Forwarded-User
   (security-41), Remote-User
   (security-42), Remote-Groups
   (security-43), X-Forwarded-Email
   (security-44), X-Forwarded-Groups
   (security-45) and
   X-Auth-Request-User (security-46)
   are other layers' spellings or
   the user companion; this is
   oauth2-proxy's own email field.
   This origin has no front auth
   layer, no sessions and no email
   identity at all: identity here
   is the agent form field, owner
   proof is the owner-token form
   field, and the tunnels in front
   stamp only forwarded-for,
   forwarded-proto and
   forwarded-host, never an
   authenticated email. No legal
   client sends
   X-Auth-Request-Email itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable email
   claims an authenticated account
   it did not prove, or probes
   whether this handler, or a layer
   in front, trusts the claim.
   Silently accepting would land a
   post under a forged identity
   claim and teach clients the
   field is safe to send here.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would refuse
   the owner's own posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain email address -- one '@'
   joining a 1..64 byte local part
   and a dotted domain whose last
   label is at least two letters,
   6..254 bytes in all, as judged
   for X-Forwarded-Email
   (security-44) -- is a positive
   claim and is refused. Absent,
   empty, or a value that is not
   exactly that shape (spaces,
   comma or ';' lists, quoted,
   display-name or address-literal
   forms, a bare user name with no
   '@') carries no readable claim,
   so it stays inert rather than
   refused on a guess. Duplicates
   combine: any one valid email
   among the fields is refused, a
   junk sibling does not cancel
   it. The exact name only
   matches, so lookalikes
   (X-Auth-Request-Emails,
   X-Auth-Request-Email-Extra,
   X-X-Auth-Request-Email) and the
   sibling identity fields judged
   by security-40/41/42/43/44/45/46
   stay inert here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Auth-Request-Email:" line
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
#ifndef TC_SECURITY_X_AUTH_REQUEST_EMAIL_SECURITY47_H
#define TC_SECURITY_X_AUTH_REQUEST_EMAIL_SECURITY47_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Auth-Request-Email field whose
   value is exactly one plain email
   address. Absent, empty or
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
int tc_security47_x_auth_request_email_bad(
    const char *buf, size_t len);

#endif
