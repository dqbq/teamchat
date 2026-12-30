/* api module: Allow header line for a 405 response (api-09).
   RFC 9110 15.5.6: a 405 response MUST carry an Allow header
   listing the methods valid for the target resource. The server
   sent 405 with no Allow, and its route check returned a plain
   bool, discarding the allowed method it had already matched,
   so a client could not learn GET from POST from the response.
   This module owns only the header line bytes; the route table
   stays in the server entry point, which passes the one allowed
   method it matched. api-15: that primary method is not the
   whole truth -- a GET route also serves HEAD (api-13) and
   OPTIONS (api-14), the POST route also serves OPTIONS -- so
   a 405 naming only GET/POST under-reported the valid
   methods, while the OPTIONS reply named them all. The
   full-list line below is now the one Allow truth for both
   replies. Pure: no socket, no SQL, no env, no allocation;
   writes into a caller buffer. */
#ifndef TEAMCHAT_API_ALLOW_HEADER_H
#define TEAMCHAT_API_ALLOW_HEADER_H
#include <stddef.h>

/* Write "Allow: <method>\r\n" (NUL-terminated) into out and
   return 1. Fail closed with an empty string and return 0 when
   the method is NULL, empty, longer than 16 bytes, or carries
   any byte that is not an HTTP token character -- so a bad
   value can never inject a second header line, and the caller
   can pass the buffer on unconditionally. Also returns 0,
   writing empty when cap allows, if out is NULL or too small
   for the whole line: a truncated Allow is never emitted. */
int tc_api_allow_header(const char *method, char *out, size_t cap);

/* Write the full Allow line for a route whose primary
   method is allowed, NUL-terminated, and return 1:
   "GET" routes also serve HEAD and OPTIONS, so
   "Allow: GET, HEAD, OPTIONS\r\n"; the "POST" route
   serves only itself and OPTIONS, so
   "Allow: POST, OPTIONS\r\n". Any other allowed value
   (NULL, empty, another method, junk bytes) fails
   closed with an empty string and 0, so no caller
   value can inject a header line and the caller can
   pass the buffer on unconditionally. Also 0, writing
   empty when cap allows, if out is NULL or too small:
   a truncated Allow is never emitted. */
int tc_api_allow_methods_header(const char *allowed,
                                char *out, size_t cap);

/* Write the server-wide Allow line for an
   asterisk-form OPTIONS (api-16, RFC 9110 9.3.7),
   NUL-terminated, and return 1:
   "Allow: GET, HEAD, POST, OPTIONS\r\n" -- every
   method this server serves on any route (GET
   routes with HEAD/OPTIONS, the POST route with
   OPTIONS). A constant, never built from caller
   bytes; 0 with an empty string when out is NULL
   or too small, so a truncated Allow is never
   emitted and the caller can pass the buffer on
   unconditionally. */
int tc_api_allow_server_header(char *out, size_t cap);

#endif
