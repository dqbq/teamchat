/* x_forwarded_groups_security45:
   refuse a valid X-Forwarded-Groups
   claim at the HTTP boundary
   (security-45). Pure logic, no
   I/O, no allocation, mirroring
   x_forwarded_email_security44 and
   remote_groups_security43.

   Why: X-Forwarded-Groups is the
   authorisation companion field a
   forward-auth layer (oauth2-proxy
   and friends) stamps beside
   X-Forwarded-User (security-41)
   and X-Forwarded-Email
   (security-44) with the already
   authenticated user's group list,
   and apps behind such a layer may
   grant roles -- admins,
   moderators -- from it instead of
   checking membership themselves.
   This origin has no front auth
   layer and no groups at all:
   identity here is the agent form
   field, owner proof is the
   owner-token form field, and the
   tunnels in front stamp only
   forwarded-for, forwarded-proto
   and forwarded-host, never a
   group list. No legal client
   sends X-Forwarded-Groups itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable group list
   claims membership it did not
   prove, or probes whether this
   handler, or a layer in front,
   authorises by the claimed
   groups. Silently accepting
   would land a post under a
   forged membership claim and
   teach clients the field is safe
   to send here.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would refuse
   the owner's own posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain group list -- one or more
   group names of letters, digits,
   '.', '_' and inner '-', joined
   by commas with optional spaces
   -- is a positive claim and is
   refused. Absent, empty, or a
   value that is not exactly that
   shape (spaces inside a name,
   empty list element, trailing
   comma, ';' or '@' forms)
   carries no readable claim, so
   it stays inert rather than
   refused on a guess. Duplicates
   combine: any one valid list
   among the fields is refused, a
   junk sibling does not cancel
   it. The exact name only
   matches, so lookalikes
   (X-Forwarded-Group,
   X-Forwarded-Groups-Extra,
   X-X-Forwarded-Groups) and the
   sibling identity fields judged
   by security-40/41/42/43/44 stay
   inert here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Forwarded-Groups:" line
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
#ifndef TC_SECURITY_X_FORWARDED_GROUPS_SECURITY45_H
#define TC_SECURITY_X_FORWARDED_GROUPS_SECURITY45_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Forwarded-Groups field whose
   value is exactly one plain
   comma-joined group list.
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
int tc_security45_x_forwarded_groups_bad(
    const char *buf, size_t len);

#endif
