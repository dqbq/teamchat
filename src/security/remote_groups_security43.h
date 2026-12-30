/* remote_groups_security43: refuse
   a Remote-Groups field at the
   HTTP boundary (security-43).
   Pure logic, no I/O, no
   allocation, mirroring
   remote_user_security42.

   Why: Remote-Groups is the
   authorisation companion field
   a forward-auth layer (Authelia
   and friends) stamps beside
   Remote-User (security-42) with
   the already authenticated
   user's group list, and apps
   behind such a layer may grant
   roles -- admins, moderators --
   from it instead of checking
   membership themselves. This
   origin has no front auth
   layer and no groups at all:
   identity here is the agent
   form field, owner proof is the
   owner-token form field, and
   the tunnels in front stamp
   only forwarded-for/proto/host,
   never a group list. No legal
   client sends Remote-Groups
   itself: browsers never add
   it, curl and the CLI send it
   only if a user sets it by
   hand. One arriving here means
   a client is claiming group
   membership it did not prove
   -- probing whether this
   handler, or a layer in front,
   authorises by the claimed
   groups -- or a layer merged
   auth state into an origin
   request. Silently accepting
   would land a post under a
   forged membership claim and
   teach clients the field is
   safe to send here.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would refuse
   the owner's own posts.

   The only legal shape: no
   Remote-Groups field at all.
   Any field -- one group, a
   comma list, empty, duplicate,
   or junk -- is refused.
   Remote-User itself is not
   judged here (that is
   security-42) and neither is
   X-Remote-User (security-40);
   the exact name only matches,
   so longer or prefixed names
   stay inert.

   Header block only: the blank
   line ends it and the body is
   never scanned, so a
   "Remote-Groups:" line inside
   a posted body is inert. Wired
   only on POST /api/post; reads
   keep their existing contract.
   Forged-claim refusal only --
   a direct non-browser client
   sends no field and can still
   claim any unreserved name, so
   exact-name "you"
   impersonation remains
   token-dependent and unsolved
   here. */
#ifndef TC_SECURITY_REMOTE_GROUPS_SECURITY43_H
#define TC_SECURITY_REMOTE_GROUPS_SECURITY43_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries any
   Remote-Groups field at all,
   whatever its value,
   duplicates too. Absent is 0.
   len is the whole received
   request, need not be
   NUL-terminated; the header
   block end is located by byte
   scan (CRLFCRLF or LFLF,
   whichever ends first), and
   with no terminator the whole
   buffer is treated as header
   block. NULL with len>0 is bad
   (unverifiable); NULL/empty is
   0 (request_line refuses an
   empty read first). */
int tc_security43_remote_groups_bad(
    const char *buf, size_t len);

#endif
