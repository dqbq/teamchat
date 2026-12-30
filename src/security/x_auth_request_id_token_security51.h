/* x_auth_request_id_token_security51:
   refuse a valid
   X-Auth-Request-Id-Token
   claim at the HTTP boundary
   (security-51). Pure logic, no
   I/O, no allocation, mirroring
   x_auth_request_access_token_
   security50.

   Why: X-Auth-Request-Id-Token
   is the OpenID Connect ID token
   oauth2-proxy's auth-request
   mode stamps (with pass-id-token
   style header passing) after it
   has authenticated the visitor,
   beside X-Auth-Request-User
   (security-46), X-Auth-Request-
   Email (security-47), X-Auth-
   Request-Groups (security-48),
   X-Auth-Request-Preferred-
   Username (security-49) and
   X-Auth-Request-Access-Token
   (security-50). Apps behind
   such a layer may trust it as
   proof of who logged in instead
   of checking credentials
   themselves; of the sibling
   stamps it is the one still
   unguarded here, and a readable
   ID token is a signed identity
   assertion, not just a name.
   This origin has no front auth
   layer and no sessions:
   identity here is the agent form
   field, owner proof is the
   owner-token form field, and
   the tunnels in front stamp only
   forwarded-for, forwarded-proto
   and forwarded-host, never an
   ID token. No legal client
   sends this field itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable ID token
   claims an authenticated
   identity it did not prove,
   leaks a credential to an origin
   that never asked for it, or
   probes whether this handler, or
   a layer in front, trusts the
   claim. Silently accepting
   would land a post under a
   forged identity assertion and
   teach clients the field is
   safe to send here; the refusal
   answer is a fixed string and
   never echoes the value.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would refuse
   the owner's own posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain ID token -- a JWT of
   20..2048 bytes: three non-empty
   base64url segments (letters,
   digits, '_', '-') joined by
   exactly two '.' separators,
   starting alphanumeric, with up
   to two trailing '=' padding on
   the final segment -- is a
   positive claim and is refused.
   Absent, empty, or a value that
   is not exactly that shape (a
   "Bearer " prefix, an opaque
   token with no dots, one or
   three dots, an empty segment,
   spaces, comma or ';' or ':'
   lists, standard-base64 '+' or
   '/', quoted forms, a short
   fragment) carries no readable
   ID-token claim, so it stays
   inert rather than refused on a
   guess. Duplicates combine: any
   one valid ID token among the
   fields is refused, a junk
   sibling does not cancel it. The
   exact name only matches, so
   lookalikes
   (X-Auth-Request-Id-Tokens,
   X-Auth-Request-Id-Token-Extra,
   X-X-Auth-Request-Id-Token) and
   the sibling identity fields
   judged by security-46/47/48/49/50
   stay inert here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Auth-Request-Id-Token:"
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
#ifndef TC_SECURITY_X_AUTH_REQUEST_ID_TOKEN_SECURITY51_H
#define TC_SECURITY_X_AUTH_REQUEST_ID_TOKEN_SECURITY51_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Auth-Request-Id-Token
   field whose value is exactly one
   plain ID token (JWT shape).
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
int tc_security51_x_auth_request_id_token_bad(
    const char *buf, size_t len);

#endif
