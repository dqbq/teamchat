/* api module: OPTIONS method semantics (api-14).
   RFC 9110 9.3.7: OPTIONS asks what communication
   options the target resource supports, and a server
   SHOULD answer with an Allow header listing the
   methods valid for that resource. This server
   answered OPTIONS on every known route with 405,
   so a client could not discover the route's methods
   without provoking an error. This module owns only
   the method judgement and the Allow list bytes for
   the one primary method the route table matched;
   the entry point keeps the route table and sends
   200 with no body. Pure: no socket, no SQL, no
   env, no allocation; writes into a caller buffer. */
#ifndef TEAMCHAT_API_OPTIONS_METHOD_H
#define TEAMCHAT_API_OPTIONS_METHOD_H
#include <stddef.h>

/* 1 only for the exact, case-sensitive method
   "OPTIONS" (HTTP methods are case-sensitive,
   RFC 9110 9.1): "options", "OPTIONS " and
   "OPTIONSX" are other methods and keep their
   405/404. NULL is not OPTIONS. */
int tc_api_is_options(const char *method);

/* Write the Allow line for a route whose primary
   method is allowed, NUL-terminated, and return 1:
   "GET" routes also serve HEAD (api-13) and this
   OPTIONS, so "Allow: GET, HEAD, OPTIONS\r\n";
   the "POST" route serves only itself and OPTIONS,
   so "Allow: POST, OPTIONS\r\n". Any other allowed
   value (NULL, empty, another method, junk bytes)
   fails closed with an empty string and 0, so no
   caller value can inject a header line and the
   caller can pass the buffer on unconditionally.
   Also 0, writing empty when cap allows, if out is
   NULL or too small: a truncated Allow is never
   emitted. */
int tc_api_options_allow_header(const char *allowed,
                                char *out, size_t cap);

#endif
