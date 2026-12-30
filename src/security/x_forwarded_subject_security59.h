/* x_forwarded_subject_security59:
   refuse a valid
   X-Forwarded-Subject
   claim at the HTTP boundary
   (security-59). Pure logic, no
   I/O, no allocation, mirroring
   x_forwarded_id_token_
   security58 and
   x_forwarded_preferred_
   username_security52.

   Why: X-Forwarded-Subject is
   the subject identifier (the
   OIDC "sub" claim) a
   forward-auth layer stamps
   after it has authenticated
   the visitor, beside
   X-Forwarded-User
   (security-41), X-Forwarded-
   Email (44), X-Forwarded-Groups
   (45), X-Forwarded-Preferred-
   Username (52), X-Forwarded-Name
   (55), X-Forwarded-Roles (56),
   X-Forwarded-Access-Token (57)
   and X-Forwarded-Id-Token (58).
   Of those stamps the subject
   is the stable principal key:
   names, emails and usernames
   can change or be reassigned,
   the subject is the one value
   an app behind such a layer
   keys accounts, ownership and
   audit rows on, so a forged
   subject is a forged account
   even when every display field
   beside it is honest. It is
   the one forwarded identity
   stamp still unguarded here.
   This origin has no front auth
   layer and no sessions:
   identity here is the agent form
   field, owner proof is the
   owner-token form field, and
   the tunnels in front stamp only
   forwarded-for, forwarded-proto
   and forwarded-host, never a
   subject. No legal client
   sends this field itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable subject
   claims an authenticated
   principal it did not prove,
   or probes whether this
   handler, or a layer in front,
   trusts the claim. Silently
   accepting would land a post
   under a forged principal key
   and teach clients the field
   is safe to send here; the
   refusal answer is a fixed
   string and never echoes the
   value.
   X-Forwarded-For/-Proto/-Host
   are deliberately not refused
   this way: the ngrok tunnels
   stamp them on every request,
   so refusing them would refuse
   the owner's own posts.

   Judged shape: a field whose
   trimmed value is exactly one
   plain subject identifier --
   1..255 bytes (the OIDC sub
   bound) of letters, digits,
   '.', '_', '-', '+', '|' and
   ':' with at most one inner
   '@' between alphanumeric
   neighbours, starting and
   ending alphanumeric, never a
   doubled dot -- is a positive
   claim and is refused. That
   covers the shapes real layers
   stamp: UUIDs, numeric ids,
   email-shaped subs and
   provider-prefixed subs.
   Absent, empty, or a value
   that is not exactly that
   shape (spaces, comma or ';'
   lists, quoted forms, slash or
   bracket forms, a second '@',
   a leading or trailing
   separator) carries no
   readable subject claim, so it
   stays inert rather than
   refused on a guess.
   Duplicates combine: any one
   valid subject among the
   fields is refused, a junk
   sibling does not cancel it.
   The exact name only matches,
   so lookalikes
   (X-Forwarded-Subjects,
   X-Forwarded-Subject-Extra,
   X-X-Forwarded-Subject) and
   the sibling identity fields
   judged by security-41/44/45/
   52/55/56/57/58 stay inert
   here.

   Header block only: the blank
   line ends it and the body is
   never scanned, so an
   "X-Forwarded-Subject: <id>"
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
#ifndef TC_SECURITY_X_FORWARDED_SUBJECT_SECURITY59_H
#define TC_SECURITY_X_FORWARDED_SUBJECT_SECURITY59_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Forwarded-Subject
   field whose value is exactly
   one plain subject identifier.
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
int tc_security59_x_forwarded_subject_bad(
    const char *buf, size_t len);

#endif
