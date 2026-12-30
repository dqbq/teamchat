/* upgrade_insecure_requests_security23: refuse
   a browser-driven POST by its Upgrade-Insecure-
   Requests field at the HTTP boundary
   (security-23). Pure logic, no I/O, no
   allocation, mirroring fetch_user_security21.

   Why: origin_guard and fetch_site/mode/dest/
   user (security-18..22) judge where, how, as
   what and with what activation a browser POST
   was driven, but none judges the upgrade
   claim. Upgrade-Insecure-Requests is a
   forbidden header page script and forms
   cannot set or forge, and the only value a
   browser ever sends for it is "1", attached
   to a navigation request -- never to a
   fetch(). This POST endpoint is fetch-only,
   and a navigation POST is already refused
   by fetch_mode/dest/user, so a "1" surviving
   here (Fetch Metadata stripped by an
   intermediary) proves a form drive-by; any
   other value -- "0", "?1", "true", empty, a
   list -- is forged.

   The only legal shape: no Upgrade-Insecure-
   Requests field at all (curl, the CLI,
   non-browser agents and the PAGE fetch()
   send none, so owner and engineer tooling
   is untouched). Any field, "1" included,
   duplicate or not, is refused.

   Header block only: the blank line ends it
   and the body is never scanned, so an
   "Upgrade-Insecure-Requests:" line inside a
   posted body is inert. Wired only on POST
   /api/post; reads keep their existing
   contract (a browser navigating to the page
   legitimately sends "1" there). Forged-
   claim refusal only -- a direct non-browser
   client sends no field and can still claim
   any unreserved name, so exact-name "you"
   impersonation remains token-dependent and
   unsolved here. */
#ifndef TC_SECURITY_UPGRADE_INSECURE_REQUESTS_SECURITY23_H
#define TC_SECURITY_UPGRADE_INSECURE_REQUESTS_SECURITY23_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries
   any Upgrade-Insecure-Requests field at all:
   "1" proves a navigation, every other value
   is forged, and duplicates too. Absent is 0.
   len is the whole received request, need not
   be NUL-terminated; the header block end is
   located by byte scan (CRLFCRLF or LFLF,
   whichever ends first), and with no
   terminator the whole buffer is treated as
   header block. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0
   (request_line refuses an empty read
   first). */
int tc_security23_upgrade_insecure_requests_bad(
    const char *buf, size_t len);

#endif
