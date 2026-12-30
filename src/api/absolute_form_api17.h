/* api module: absolute-form request target (api-17).
   RFC 9112 3.2.2: a server MUST accept the
   absolute-form request target ("GET http://host/api/
   rooms HTTP/1.1"), the form a proxy sends, and use
   the Host field for the authority. This server only
   knew origin-form ("/api/rooms") and asterisk-form
   ("OPTIONS *", api-16), so a proxied request that a
   proxy routed here answered 404 even though the same
   route in origin-form worked -- two parsers
   disagreeing about one request. This module owns
   only the target judgement: it extracts the
   path-plus-query an absolute-form target names, so
   the entry point can dispatch it exactly as the
   origin-form spelling. Pure: no socket, no SQL, no
   env, no allocation; writes into a caller buffer. */
#ifndef TEAMCHAT_API_ABSOLUTE_FORM_API17_H
#define TEAMCHAT_API_ABSOLUTE_FORM_API17_H
#include <stddef.h>

/* If target is an absolute-form URI with an http or
   https scheme (scheme case-insensitive) and a
   non-empty authority of host characters
   ([A-Za-z0-9._~%:-] plus [ ] for an IPv6 literal;
   no userinfo "@"), write its path-plus-query into
   out, NUL-terminated, and return 1: an absent path
   becomes "/", a query-only target becomes "/?..".
   The authority is dropped, never trusted -- Host
   stays the authority truth (RFC 9112 3.2.2).
   Anything else returns 0 with out empty when cap
   allows: origin/asterisk/authority-form, another
   scheme, an empty or junk authority, a fragment
   "#", a backslash, control/space bytes, NULL, or
   an out too small for the whole path -- a
   truncated path is never emitted, so a near miss
   keeps its 404/405 instead of routing elsewhere. */
int tc_api_absolute_form_path_api17(const char *target,
                                    char *out, size_t cap);

#endif
