/* api module: judge the declared Content-Type of a form
   POST (api-12, api-10's leftover). The post handler
   parses the body as urlencoded form fields, but nothing
   judged the declaration: a body declared as JSON, plain
   text or multipart was silently misread as form fields
   instead of refused, so a client that believed it sent
   one shape had another shape stored. RFC 9110 gives
   that refusal its own status, 415 Unsupported Media
   Type, and the entry point answers it before the
   handler, so nothing lands.

   Allowed shapes, deliberately narrow:
   - no Content-Type field at all (legacy curl/agent
     clients post without one; refusing them would break
     working senders for a declaration they never made);
   - exactly one field whose value is
     application/x-www-form-urlencoded, ASCII
     case-insensitive, optionally followed by one
     charset parameter ("; charset=utf-8", OWS around
     the separators tolerated, token value only).
   An empty value, a duplicate field (even identical),
   any other media type, an unknown or repeated
   parameter, or trailing junk is refused. The field
   name match is exact and case-insensitive, so a
   lookalike field neither satisfies nor violates the
   rule, and the token inside another field's value is
   inert.

   Pure: no socket, no SQL, no env, no allocation. The
   route stays in the entry point; this module only
   judges header bytes it is handed. Scope is the header
   block only -- the blank line ends it and the body is
   never scanned, so a Content-Type line inside a posted
   body is inert. */
#ifndef TEAMCHAT_API_POST_CONTENT_TYPE_H
#define TEAMCHAT_API_POST_CONTENT_TYPE_H
#include <stddef.h>

/* 1 if the header block in buf[0..len) declares a
   Content-Type this form endpoint must refuse with 415:
   empty, duplicate, a media type other than the one
   form type, or a parameter shape outside the single
   optional charset. Absent, or the one legal declared
   form type, is 0. len is the whole received request,
   need not be NUL-terminated; the header block end is
   located by byte scan (CRLFCRLF or LFLF, whichever
   ends first), and with no terminator the whole buffer
   is treated as header block. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0 (the request-line
   guard refuses an empty read first). */
int tc_api_post_content_type_bad(const char *buf,
                                 size_t len);

#endif
