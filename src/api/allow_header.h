/* api module: Allow header line for a 405 response (api-09).
   RFC 9110 15.5.6: a 405 response MUST carry an Allow header
   listing the methods valid for the target resource. The server
   sent 405 with no Allow, and its route check returned a plain
   bool, discarding the allowed method it had already matched,
   so a client could not learn GET from POST from the response.
   This module owns only the header line bytes; the route table
   stays in the server entry point, which passes the one allowed
   method it matched. Pure: no socket, no SQL, no env, no
   allocation; writes into a caller buffer. */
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

#endif
