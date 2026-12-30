/* api module: judge the declared
   Delta-Base request field
   (api-49), after api-48 A-IM.
   Delta-Base (RFC 3229 delta
   encoding) names, by entity-tag,
   the base instance the client
   already holds, so the origin
   can answer with a delta
   against that base instead of
   the full representation. This
   origin stores no base
   instances, computes no delta
   and never sends IM, so a
   client sending
   'Delta-Base: "abc"' was
   silently served a full
   response as if its base had
   been considered. The truthful
   answer is 400 before the
   handler; resend without the
   field. No browser or proxy
   stamps it: ngrok adds
   forwarded-host fields, never
   this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one valid entity-tag
   -- unquoted, unterminated, a
   space or quote inside the
   opaque tag, a weak prefix
   with no quoted tag, or junk
   after the closing quote -- no
   readable base, inert rather
   than refused on a guess,
   mirroring api-48.
   One valid entity-tag (RFC 9110
   8.8.3: optional "W/" then a
   quoted opaque tag of etagc,
   empty allowed) in any
   Delta-Base field is refused
   on any method; duplicates
   combine (RFC 9110 5.3), so a
   later invalid field cancels
   nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Delta-Base2, X-Delta-Base,
   A-IM) and body lines are
   inert here.
   Pure: no socket, SQL, env or
   allocation. Routes stay in the
   entry point. */
#ifndef TEAMCHAT_API_DELTA_BASE_API49_H
#define TEAMCHAT_API_DELTA_BASE_API49_H
#include <stddef.h>
/* 1 if buf[0..len) declares a
   Delta-Base this origin cannot
   honour (400). Absent, empty
   or invalid-entity-tag is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_delta_base_bad_api49(
    const char *buf, size_t len);
#endif
