/* x_forwarded_name_security55:
   refuse a valid X-Forwarded-Name
   claim at the HTTP boundary
   (security-55). Pure logic, no
   I/O, no allocation, mirroring
   remote_name_security54.

   Why: X-Forwarded-Name is the
   display-name field a
   forward-auth layer stamps
   beside X-Forwarded-User
   (security-41), X-Forwarded-
   Email (44), X-Forwarded-
   Groups (45) and X-Forwarded-
   Preferred-Username (52)
   with the
   already authenticated user's
   name, and apps behind such a
   layer may trust it as the
   logged-in person's name for
   display, audit or owner
   checks. This origin has no
   front auth layer and no
   display-name identity at
   all: identity here is the
   agent form field, owner
   proof is the owner-token
   form field, and the tunnels
   in front stamp only
   forwarded-for, forwarded-
   proto and forwarded-host,
   never a name. No legal
   client sends X-Forwarded-Name
   itself: browsers never add
   it, curl and the CLI send it
   only if a user sets it by
   hand. One arriving here with
   a readable display name
   claims an authenticated
   identity it did not prove,
   or probes whether this
   handler, or a layer in
   front, authorises by the
   claimed name. Silently
   accepting would land a post
   under a forged identity
   claim and teach clients the
   field is safe to send here.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would
   refuse the owner's own
   posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain display name -- letter
   words (ASCII or UTF-8 bytes)
   separated by single spaces,
   with hyphen, apostrophe or
   period only between letters
   (period may also end a word
   or the name, as in initials)
   -- is a positive claim and
   is refused. Absent, empty,
   or a value that is not
   exactly that shape (digits,
   '@', underscores, doubled
   spaces, leading or trailing
   punctuation) carries no
   readable claim, so it stays
   inert rather than refused on
   a guess. Duplicates combine:
   any one valid name among
   the fields is refused, a
   junk sibling does not cancel
   it. The exact name only
   matches, so lookalikes
   (X-Forwarded-Names,
   X-X-Forwarded-Name) and the
   sibling identity fields
   judged by security-41/44/
   45/52/54 stay inert
   here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so a
   "X-Forwarded-Name:" line inside
   a posted body is inert.
   Wired on known routes with a
   400 refusal; unknown routes
   keep their 404. Forged-claim
   refusal only -- a direct
   non-browser client sends no
   field and can still claim
   any unreserved name, so
   exact-name "you"
   impersonation remains
   token-dependent and unsolved
   here. */
#ifndef TC_SECURITY_X_FORWARDED_NAME_SECURITY55_H
#define TC_SECURITY_X_FORWARDED_NAME_SECURITY55_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries a
   X-Forwarded-Name field whose
   value is exactly one plain
   display name. Absent, empty
   or invalid-shaped is 0. len
   is the whole received
   request, need not be
   NUL-terminated; the header
   block end is located by
   byte scan (CRLFCRLF or
   LFLF, whichever ends first),
   and with no terminator the
   whole buffer is treated as
   header block. NULL with
   len>0 is bad (unverifiable);
   NULL/empty is 0
   (request_line refuses an
   empty read first). */
int tc_security55_x_forwarded_name_bad(
    const char *buf, size_t len);

#endif
