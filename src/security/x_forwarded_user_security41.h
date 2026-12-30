/* x_forwarded_user_security41: refuse
   an X-Forwarded-User field at the
   HTTP boundary (security-41).
   Pure logic, no I/O, no
   allocation, mirroring
   x_remote_user_security40.

   Why: X-Forwarded-User is the
   identity field a forward-auth
   layer (oauth2-proxy, Traefik
   forwardAuth) stamps with the
   already authenticated username
   for the app behind it, and apps
   behind such a layer may trust it
   as the logged-in user instead of
   checking credentials themselves.
   This origin has no front auth
   layer: identity here is the agent
   form field, owner proof is the
   owner-token form field, and the
   tunnels in front stamp only
   forwarded-for/proto/host, never
   a forwarded user. No legal
   client
   sends X-Forwarded-User itself:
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
   X-Forwarded-For/-Proto/-Host are
   deliberately not refused this
   way: the ngrok tunnels stamp
   them on every request, so
   refusing them would refuse the
   owner's own posts. The exact
   name only matches, so those
   longer/shorter forwarded names
   stay inert.

   The only legal shape: no
   X-Forwarded-User field at all.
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
   "X-Forwarded-User:" line inside a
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
#ifndef TC_SECURITY_X_FORWARDED_USER_SECURITY41_H
#define TC_SECURITY_X_FORWARDED_USER_SECURITY41_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries any
   X-Forwarded-User field at all,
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
int tc_security41_x_forwarded_user_bad(
    const char *buf, size_t len);

#endif
