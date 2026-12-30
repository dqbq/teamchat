/* x_auth_request_access_token_security50:
   refuse a valid
   X-Auth-Request-Access-Token
   claim at the HTTP boundary
   (security-50). Pure logic, no
   I/O, no allocation, mirroring
   x_auth_request_user_security46 and
   x_auth_request_preferred_username_
   security49.

   Why: X-Auth-Request-Access-Token
   is the credential oauth2-proxy's
   auth-request mode stamps (with
   pass-access-token) after it has
   authenticated the visitor, beside
   X-Auth-Request-User
   (security-46), X-Auth-Request-
   Email (security-47), X-Auth-
   Request-Groups (security-48) and
   X-Auth-Request-Preferred-
   Username (security-49). Apps
   behind such a layer may trust it
   as a bearer credential for the
   logged-in user instead of
   checking credentials themselves;
   of the sibling stamps it is the
   one still unguarded here, and
   the most sensitive: a readable
   token is a live credential, not
   just a name. This origin has no
   front auth layer and no
   sessions: identity here is the
   agent form field, owner proof is
   the owner-token form field, and
   the tunnels in front stamp only
   forwarded-for, forwarded-proto
   and forwarded-host, never an
   access token. No legal client
   sends this field itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable token
   claims an authenticated identity
   it did not prove, leaks a
   credential to an origin that
   never asked for it, or probes
   whether this handler, or a layer
   in front, trusts the claim.
   Silently accepting would land a
   post under a forged credential
   claim and teach clients the
   field is safe to send here; the
   refusal answer is a fixed string
   and never echoes the value.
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
   (X-Auth-Request-Access-Tokens,
   X-Auth-Request-Access-Token-
   Extra, X-X-Auth-Request-Access-
   Token) and the sibling identity
   fields judged by
   security-46/47/48/49 stay inert
   here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Auth-Request-Access-Token:"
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
#ifndef TC_SECURITY_X_AUTH_REQUEST_ACCESS_TOKEN_SECURITY50_H
#define TC_SECURITY_X_AUTH_REQUEST_ACCESS_TOKEN_SECURITY50_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Auth-Request-Access-Token
   field whose value is exactly one
   plain access token. Absent, empty or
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
int tc_security50_x_auth_request_access_token_bad(
    const char *buf, size_t len);

#endif
