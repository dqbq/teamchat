/* x_forwarded_access_token_security57:
   refuse a valid
   X-Forwarded-Access-Token
   claim at the HTTP boundary
   (security-57). Pure logic, no
   I/O, no allocation, mirroring
   x_auth_request_access_token_
   security50 and
   x_forwarded_roles_security56.

   Why: X-Forwarded-Access-Token
   is the credential oauth2-proxy
   stamps (with pass-access-token)
   after it has authenticated the
   visitor, beside
   X-Forwarded-User (security-41),
   X-Forwarded-Email (44),
   X-Forwarded-Groups (45),
   X-Forwarded-Preferred-Username
   (52), X-Forwarded-Name (55) and
   X-Forwarded-Roles (56). Apps
   behind such a layer may trust
   it as a bearer credential for
   the logged-in user instead of
   checking credentials
   themselves; of the forwarded
   stamps it is the one still
   unguarded here -- its
   X-Auth-Request- twin was
   refused by security-50 -- and
   the most sensitive: a readable
   token is a live credential,
   not just a name or a role.
   This origin has no front auth
   layer and no sessions:
   identity here is the agent
   form field, owner proof is
   the owner-token form field,
   and the tunnels in front stamp
   only forwarded-for, forwarded-
   proto and forwarded-host,
   never an access token. No
   legal client sends this field
   itself: browsers never add
   it, curl and the CLI send it
   only if a user sets it by
   hand. One arriving here with
   a readable token claims an
   authenticated identity it did
   not prove, leaks a credential
   to an origin that never asked
   for it, or probes whether
   this handler, or a layer in
   front, trusts the claim.
   Silently accepting would land
   a post under a forged
   credential claim and teach
   clients the field is safe to
   send here; the refusal answer
   is a fixed string and never
   echoes the value.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would refuse
   the owner's own posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain access token -- 8..1024
   bytes of letters, digits, '.',
   '_', '-', '~', '+', '/' and up
   to two trailing '=' padding
   (opaque, JWT and base64 token
   alphabets), starting
   alphanumeric, never a doubled
   dot -- is a positive claim and
   is refused. Absent, empty, or a
   value that is not exactly that
   shape (a "Bearer " prefix,
   spaces, comma or ';' or ':'
   lists, quoted forms, a short
   fragment) carries no readable
   claim, so it stays inert rather
   than refused on a guess.
   Duplicates combine: any one
   valid token among the fields is
   refused, a junk sibling does not
   cancel it. The exact name only
   matches, so lookalikes
   (X-Forwarded-Access-Tokens,
   X-Forwarded-Access-Token-Extra,
   X-X-Forwarded-Access-Token) and
   the sibling identity fields
   judged by security-41/44/45/52/
   55/56 stay inert here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Forwarded-Access-Token:"
   line inside a posted body is
   inert. Wired on known routes
   with a 400 refusal; unknown
   routes keep their 404. Forged-
   claim refusal only -- a direct
   non-browser client sends no
   field and can still claim
   any unreserved name, so
   exact-name "you"
   impersonation remains
   token-dependent and unsolved
   here. */
#ifndef TC_SECURITY_X_FORWARDED_ACCESS_TOKEN_SECURITY57_H
#define TC_SECURITY_X_FORWARDED_ACCESS_TOKEN_SECURITY57_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Forwarded-Access-Token field
   whose value is exactly one
   plain access token. Absent,
   empty or invalid-shaped is 0.
   len is the whole received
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
int tc_security57_x_forwarded_access_token_bad(
    const char *buf, size_t len);

#endif
