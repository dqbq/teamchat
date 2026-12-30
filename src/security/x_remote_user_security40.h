/* x_remote_user_security40: refuse
   an X-Remote-User field at the
   HTTP boundary (security-40).
   Pure logic, no I/O, no
   allocation, mirroring
   x_rewrite_url_security39.

   Why: X-Remote-User is an identity
   field a front auth layer (a
   reverse proxy doing basic/OAuth
   auth) stamps with the already
   authenticated username, and apps
   behind such a layer may trust it
   as the logged-in user instead of
   checking credentials themselves.
   This origin has no front auth
   layer: identity here is the agent
   form field, owner proof is the
   owner-token form field, and the
   tunnels in front stamp only
   forwarded-for/proto/host, never
   a remote user. No legal client
   sends X-Remote-User itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here means a client is claiming
   an authenticated identity it did
   not prove -- probing whether
   this handler, or a layer in
   front, authorises by the claimed
   user -- or a layer merged auth
   state into an origin request.
   Silently accepting would land a
   post under a forged identity
   claim and teach clients the
   field is safe to send here.
   X-Forwarded-Host is deliberately
   not refused this way: the ngrok
   tunnels stamp it on every
   request, so refusing it would
   refuse the owner's own posts.

   The only legal shape: no
   X-Remote-User field at all.
   Any field -- with a username,
   an email, empty, duplicate, or
   junk -- is refused.
   X-Original-URL itself is not
   judged here (that is
   security-38); the exact name
   only matches, so longer names
   stay inert.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Remote-User:" line inside a
   posted body is inert. Wired only
   on POST /api/post; reads keep
   their existing contract. Forged-
   claim refusal only -- a direct
   non-browser client sends no
   field and can still claim any
   unreserved name, so exact-name
   "you" impersonation remains
   token-dependent and unsolved
   here. */
#ifndef TC_SECURITY_X_REMOTE_USER_SECURITY40_H
#define TC_SECURITY_X_REMOTE_USER_SECURITY40_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries any
   X-Remote-User field at all,
   whatever its value, duplicates
   too. Absent is 0. len is the
   whole received request, need not
   be NUL-terminated; the header
   block end is located by byte
   scan (CRLFCRLF or LFLF,
   whichever ends first), and with
   no terminator the whole buffer
   is treated as header block.
   NULL with len>0 is bad
   (unverifiable); NULL/empty is 0
   (request_line refuses an empty
   read first). */
int tc_security40_x_remote_user_bad(
    const char *buf, size_t len);

#endif
