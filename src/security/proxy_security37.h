/* proxy_security37: refuse a Proxy
   field at the HTTP boundary
   (security-37). Pure logic, no I/O,
   no allocation, mirroring
   via_security36.

   Why: Proxy is no standard request
   field at all -- it is the httpoxy
   field (CVE-2016-5385): CGI-style
   layers map a Proxy header onto the
   HTTP_PROXY environment variable, so
   a client naming its own proxy can
   reroute a server's outbound
   requests through an attacker hop.
   This origin makes no outbound
   requests and sits behind no client-
   chosen proxy for its fetch-only
   POST, and no legal client sends
   Proxy itself: browsers never add
   it, curl and the CLI read proxy
   settings from the environment or
   flags, never emit this field, and
   owner proof here is the owner-token
   form field. One arriving here means
   a client is probing whether this
   handler, or a layer in front,
   honours a client-named proxy hop,
   or a layer merged proxy state into
   an origin request. Silently
   accepting would land a post under
   a forged proxy claim and teach
   clients the field is safe to send
   here.

   The only legal shape: no Proxy
   field at all. Any field -- with a
   URL, empty, duplicate, or junk --
   is refused. Proxy-Connection,
   Proxy-Authorization,
   Proxy-Authenticate and Via
   themselves are not judged here
   (security-30/32/35/36 own them);
   the exact name only matches, so
   those longer names stay inert.

   Header block only: the blank line
   ends it and the body is never
   scanned, so a "Proxy:" line inside
   a posted body is inert. Wired only
   on POST /api/post; reads keep
   their existing contract. Forged-
   claim refusal only -- a direct
   non-browser client sends no field
   and can still claim any unreserved
   name, so exact-name "you"
   impersonation remains token-
   dependent and unsolved here. */
#ifndef TC_SECURITY_PROXY_SECURITY37_H
#define TC_SECURITY_PROXY_SECURITY37_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any Proxy field at all,
   whatever its value, duplicates too.
   Absent is 0. len is the whole
   received request, need not be
   NUL-terminated; the header block
   end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the
   whole buffer is treated as header
   block. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0
   (request_line refuses an empty read
   first). */
int tc_security37_proxy_bad(
    const char *buf, size_t len);

#endif
