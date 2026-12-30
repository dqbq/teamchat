/* api module: judge the declared
   Prefer field (api-28), distinct
   from api-27 Content-Digest.
   Nothing judged it: a client
   declaring a preference (RFC 7240,
   e.g. "return=minimal",
   "respond-async", "wait=5",
   "handling=strict") asks the origin
   to handle the request a specific
   way and expects a
   Preference-Applied field when it
   does, yet the field was silently
   ignored -- a POST landed and
   answered exactly as if no
   preference had been declared, so
   the client could believe e.g. a
   minimal or asynchronous handling
   had been applied when it had not.
   This server honours no preference
   and applies none, so the truthful
   answer is 400 before the handler,
   and a refused POST lands nothing;
   the client can resend without the
   field.

   Allowed shapes, deliberately narrow:
   - no Prefer field at all (curl,
     agents and the PAGE fetch send
     none);
   - an empty field, which declares
     no preference.
   Any non-empty value is refused,
   whatever preference it names and
   whether or not it is well-formed:
   an unhonoured preference and a
   malformed one are equally
   unapplied here, and duplicate
   fields (one combined list,
   RFC 9110 5.3) declare a preference
   if any of them is non-empty. The
   field name match is exact and
   case-insensitive, so a lookalike
   field is inert, as is a Prefer
   line inside a body.

   Pure: no socket, no SQL, no env, no
   allocation. Routes stay in the entry
   point; this module only judges header
   bytes it is handed. Actually
   honouring preferences (and
   Preference-Applied) is not in this
   slice. */
#ifndef TEAMCHAT_API_PREFER_API28_H
#define TEAMCHAT_API_PREFER_API28_H
#include <stddef.h>

/* 1 if the header block in buf[0..len)
   declares a non-empty Prefer this
   origin cannot honour and must
   refuse 400. Absent or empty fields
   are 0. len need not be
   NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first). NULL
   with len>0 is bad (unverifiable);
   NULL/empty buf is 0 (the
   request-line guard refuses an empty
   read first). */
int tc_api_prefer_bad_api28(
    const char *buf, size_t len);

#endif
