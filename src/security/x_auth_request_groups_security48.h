/* x_auth_request_groups_security48:
   refuse a valid X-Auth-Request-Groups
   claim at the HTTP boundary
   (security-48). Pure logic, no
   I/O, no allocation, mirroring
   x_auth_request_email_security47 and
   x_forwarded_groups_security45.

   Why: X-Auth-Request-Groups is the
   authorisation companion field
   oauth2-proxy's auth-request mode
   stamps beside X-Auth-Request-User
   (security-46) and
   X-Auth-Request-Email (security-47)
   with the already authenticated
   user's group list, and apps behind
   such a layer may grant roles --
   admins, moderators -- from it
   instead of checking membership
   themselves. It is distinct from
   the fields already judged:
   X-Remote-User (security-40),
   X-Forwarded-User (security-41),
   Remote-User (security-42),
   Remote-Groups (security-43),
   X-Forwarded-Email (security-44),
   X-Forwarded-Groups (security-45),
   X-Auth-Request-User (security-46)
   and X-Auth-Request-Email
   (security-47) are other layers'
   spellings or the user/email
   companions; this is oauth2-proxy's
   own groups field. This origin has
   no front auth layer and no groups
   at all: identity here is the agent
   form field, owner proof is the
   owner-token form field, and the
   tunnels in front stamp only
   forwarded-for, forwarded-proto and
   forwarded-host, never a group
   list. No legal client sends
   X-Auth-Request-Groups itself:
   browsers never add it, curl and
   the CLI send it only if a user
   sets it by hand. One arriving
   here with a readable group list
   claims membership it did not
   prove, or probes whether this
   handler, or a layer in front,
   authorises by the claimed groups.
   Silently accepting would land a
   post under a forged membership
   claim and teach clients the field
   is safe to send here.
   X-Forwarded-For/-Proto/-Host are
   deliberately not refused this way:
   the ngrok tunnels stamp them on
   every request, so refusing them
   would refuse the owner's own
   posts.

   Judged shape: a field whose
   trimmed value is exactly one plain
   group list -- one or more group
   names of letters, digits, '.',
   '_' and inner '-', joined by
   commas with optional spaces, as
   judged for X-Forwarded-Groups
   (security-45) -- is a positive
   claim and is refused. Absent,
   empty, or a value that is not
   exactly that shape (spaces inside
   a name, empty list element,
   trailing comma, ';' or '@' forms)
   carries no readable claim, so it
   stays inert rather than refused
   on a guess. Duplicates combine:
   any one valid list among the
   fields is refused, a junk sibling
   does not cancel it. The exact
   name only matches, so lookalikes
   (X-Auth-Request-Group,
   X-Auth-Request-Groups-Extra,
   X-X-Auth-Request-Groups) and the
   sibling identity fields judged by
   security-40/41/42/43/44/45/46/47
   stay inert here.

   Header block only: the blank line
   ends it and the body is never
   scanned, so an
   "X-Auth-Request-Groups:" line
   inside a posted body is inert.
   Wired on known routes with a 400
   refusal; unknown routes keep
   their 404. Forged-claim refusal
   only -- a direct non-browser
   client sends no field and can
   still claim any unreserved name,
   so exact-name "you" impersonation
   remains token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_X_AUTH_REQUEST_GROUPS_SECURITY48_H
#define TC_SECURITY_X_AUTH_REQUEST_GROUPS_SECURITY48_H

#include <stddef.h>

/* 1 if the header block in
   buf[0..len) carries an
   X-Auth-Request-Groups field whose
   value is exactly one plain
   comma-joined group list. Absent,
   empty or invalid-shaped is 0. len
   is the whole received request,
   need not be NUL-terminated; the
   header block end is located by
   byte scan (CRLFCRLF or LFLF,
   whichever ends first), and with
   no terminator the whole buffer is
   treated as header block. NULL
   with len>0 is bad (unverifiable);
   NULL/empty is 0 (request_line
   refuses an empty read first). */
int tc_security48_x_auth_request_groups_bad(
    const char *buf, size_t len);

#endif
