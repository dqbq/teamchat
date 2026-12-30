/* api module: Content-Type header line for a response
   (api-11). The single response formatter interpolated the
   caller's media type straight into the header block with
   %s, unchecked: every caller passes a literal today, but
   the formatter itself drew no line, so one future caller
   passing a value with CR/LF in it would inject whole
   extra header lines into every response it touched.
   Cache-Control/no-store already rides the security
   headers and Allow/Date landed as api-09/api-10, so this
   is the next header the formatter emits without owning.
   This module owns only the header line bytes and the
   media-type grammar check; callers keep choosing the
   type. Pure: no socket, no SQL, no env, no allocation;
   writes into a caller buffer. */
#ifndef TEAMCHAT_API_CONTENT_TYPE_H
#define TEAMCHAT_API_CONTENT_TYPE_H
#include <stddef.h>

/* Write "Content-Type: <type>\r\n" (NUL-terminated) into
   out and return 1 when type is a strict media type:
   token "/" token, then zero or more "; name=value"
   parameters, every name and value an RFC 9110 token,
   64 bytes at most overall -- the shapes this server
   actually sends, with no quoted-string form to misparse.
   A NULL, empty, over-long or off-grammar type (CR, LF,
   colon, spaces outside the one parameter separator, a
   missing half) never reaches the wire: the fallback
   line "Content-Type: text/plain\r\n" is written instead
   and 0 returned, so the caller can pass the buffer on
   unconditionally and the body is still described, just
   plainly. Also returns 0, writing empty when cap allows,
   if out is NULL or too small for the whole line (or for
   the fallback): a truncated Content-Type is never
   emitted. */
int tc_api_content_type_header(const char *type, char *out,
                               size_t cap);

#endif
