/* api module: judge the declared Content-Encoding
   of a form POST (api-18). The post handler parses
   the body bytes as urlencoded form fields exactly
   as received, but nothing judged the coding
   declaration: a body declared "Content-Encoding:
   gzip" was silently misread as form fields instead
   of refused, so a client that believed it sent a
   compressed shape had another shape stored (or a
   garbled partial one). RFC 9110 8.4.1: a server
   that receives a content coding it does not
   understand SHOULD respond 415; the entry point
   answers that before the handler, so nothing
   lands.

   Allowed shapes, deliberately narrow:
   - no Content-Encoding field at all (every current
     curl/agent/PAGE sender posts uncoded);
   - exactly one field whose value is the single
     token "identity", ASCII case-insensitive, OWS
     around it tolerated -- the one coding this
     server actually applies, i.e. none.
   Any other coding (gzip, deflate, br, compress,
   an unknown token), a list ("gzip, identity"
   names two codings applied in order, RFC 9110
   8.4), an empty value, a duplicate field (even
   identical "identity" twice), a parameter, or
   trailing junk is refused. The field name match
   is exact and case-insensitive, so a lookalike
   field neither satisfies nor violates the rule,
   and the token inside another field's value is
   inert.

   Pure: no socket, no SQL, no env, no allocation.
   The route stays in the entry point; this module
   only judges header bytes it is handed. Scope is
   the header block only -- the blank line ends it
   and the body is never scanned, so a
   Content-Encoding line inside a posted body is
   inert. */
#ifndef TEAMCHAT_API_CONTENT_ENCODING_API18_H
#define TEAMCHAT_API_CONTENT_ENCODING_API18_H
#include <stddef.h>

/* 1 if the header block in buf[0..len) declares a
   Content-Encoding this form endpoint must refuse
   with 415: any coding other than a single
   "identity", a list, empty, or duplicate. Absent,
   or the one legal "identity", is 0. len is the
   whole received request, need not be
   NUL-terminated; the header block end is located
   by byte scan (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the whole buffer
   is treated as header block. NULL with len>0 is
   bad (unverifiable); NULL/empty is 0 (the
   request-line guard refuses an empty read
   first). */
int tc_api_content_encoding_bad_api18(const char *buf,
                                      size_t len);

#endif
