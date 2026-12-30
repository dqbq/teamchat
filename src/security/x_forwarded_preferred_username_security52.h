/* x_forwarded_preferred_username_security52:
   refuse a valid
   X-Forwarded-Preferred-Username
   claim at the HTTP boundary
   (security-52). Pure logic, no
   I/O, no allocation, mirroring
   x_forwarded_user_security41 and
   x_auth_request_preferred_username_
   security49.

   Why: X-Forwarded-Preferred-Username
   is the display-name field
   oauth2-proxy's forwarded mode
   stamps after it has authenticated
   the visitor, beside
   X-Forwarded-User (security-41),
   X-Forwarded-Email (security-44)
   and X-Forwarded-Groups
   (security-45), and apps behind
   such a layer may trust it as the
   logged-in name instead of
   checking credentials themselves.
   It is distinct from
   X-Auth-Request-Preferred-Username
   (security-49), the auth-request
   mode stamp already judged; the
   forwarded-mode stamp was still
   unguarded here. This origin has
   no front auth layer and no
   sessions: identity here is the
   agent form field, owner proof is
   the owner-token form field, and
   the tunnels in front stamp only
   forwarded-for, forwarded-proto
   and forwarded-host, never an
   authenticated user. No legal
   client sends this field itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable preferred
   username claims an authenticated
   identity it did not prove, or
   probes whether this handler, or
   a layer in front, trusts the
   claim. Silently accepting would
   land a post under a forged
   identity claim and teach clients
   the field is safe to send here.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request, so
   refusing them would refuse the
   owner's own posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain preferred username --
   1..128 bytes of letters, digits,
   '.', '_', '-', '+' and at most
   one inner '@' (oauth2-proxy may
   stamp an email-shaped name),
   starting and ending
   alphanumeric, never a doubled
   dot -- is a positive claim and
   is refused. Absent, empty, or a
   value that is not exactly that
   shape (spaces, comma or ';'
   lists, quoted or slash forms)
   carries no readable claim, so
   it stays inert rather than
   refused on a guess. Duplicates
   combine: any one valid name
   among the fields is refused, a
   junk sibling does not cancel it.
   The exact name only matches, so
   lookalikes
   (X-Forwarded-Preferred-Usernames,
   X-Forwarded-Preferred-Username-
   Extra, X-X-Forwarded-Preferred-
   Username) and the sibling
   identity fields judged by
   security-41/44/45/49 stay inert
   here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Forwarded-Preferred-Username:"
   line inside a posted body is
   inert. Wired on known routes
   with a 400 refusal; unknown
   routes keep their 404.
   Forged-claim refusal only -- a
   direct non-browser client sends
   no field and can still claim any
   unreserved name, so exact-name
   "you" impersonation remains
   token-dependent and unsolved
   here. */
#ifndef TC_SECURITY_X_FORWARDED_PREFERRED_USERNAME_SECURITY52_H
#define TC_SECURITY_X_FORWARDED_PREFERRED_USERNAME_SECURITY52_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Forwarded-Preferred-Username
   field whose value is exactly one
   plain preferred username. Absent,
   empty or invalid-shaped is 0.
   len is the whole received
   request, need not be
   NUL-terminated; the header block
   end is located by byte scan
   (CRLFCRLF or LFLF, whichever
   ends first), and with no
   terminator the whole buffer is
   treated as header block. NULL
   with len>0 is bad (unverifiable);
   NULL/empty is 0 (request_line
   refuses an empty read first). */
int tc_security52_x_forwarded_preferred_username_bad(
    const char *buf, size_t len);

#endif
