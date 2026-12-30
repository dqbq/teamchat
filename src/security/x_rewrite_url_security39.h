/* x_rewrite_url_security39: refuse
   an X-Rewrite-URL field at the
   HTTP boundary (security-39).
   Pure logic, no I/O, no
   allocation, mirroring
   x_original_url_security38.

   Why: X-Rewrite-URL is a rewrite
   field a front layer (IIS/ARR and
   some reverse proxies) stamps with
   the rewritten URL, and apps or
   frameworks behind such a layer
   may trust it for routing, auth
   or the "real" path instead of
   the request line. This origin
   does no rewriting: the route is
   the request line itself, there
   is no front layer stamping a
   rewritten URL for its fetch-only
   POST, and no legal client sends
   X-Rewrite-URL itself: browsers
   never add it, curl and the CLI
   send it only if a user sets it
   by hand, and owner proof here
   is the owner-token form field.
   One arriving here means a client
   is claiming a different rewritten
   path than it asked for -- probing
   whether this handler, or a layer
   in front, routes or authorises
   by the claimed URL -- or a layer
   merged rewrite state into an
   origin request. Silently
   accepting would land a post
   under a forged rewritten-path
   claim and teach clients the
   field is safe to send here.

   The only legal shape: no
   X-Rewrite-URL field at all.
   Any field -- with a path, a full
   URL, empty, duplicate, or junk
   -- is refused. X-Original-URL
   itself is not judged here (that
   is security-38); the exact name
   only matches, so longer names
   stay inert.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Rewrite-URL:" line inside a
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
#ifndef TC_SECURITY_X_REWRITE_URL_SECURITY39_H
#define TC_SECURITY_X_REWRITE_URL_SECURITY39_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries any
   X-Rewrite-URL field at all,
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
int tc_security39_x_rewrite_url_bad(
    const char *buf, size_t len);

#endif
