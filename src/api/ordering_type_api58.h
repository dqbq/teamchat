/* api module: judge the declared
   Ordering-Type request field
   (api-58), after api-57
   Position. Ordering-Type
   (RFC 3648 sec 5.1, WebDAV
   Ordered Collections) declares
   the ordering semantics of a
   collection being created:
   Ordering-Type = absoluteURI
   (RFC 2396 sec 3), e.g.
   DAV:custom, DAV:unordered or
   an http URI naming the order.
   This origin is not WebDAV: it
   has no ordered collections
   and no ordering semantics to
   set, so a client sending a
   valid Ordering-Type was
   silently served as if its
   declaration had been honoured.
   The truthful answer is 400
   before the handler; resend
   without the field. No browser
   or proxy stamps it: ngrok
   adds forwarded-host fields,
   never this.
   Allowed: no field, an empty
   field, or a value that is not
   exactly one RFC 2396
   absoluteURI -- no scheme, a
   relative reference, a space,
   a fragment, a bad percent
   escape -- no readable
   instruction, inert rather
   than refused on a guess,
   mirroring api-57.
   One exact absoluteURI value
   in any Ordering-Type field is
   refused on any method;
   duplicates combine (RFC 9110
   5.3), so a later invalid
   field cancels nothing.
   Exact case-insensitive name
   match, so lookalikes
   (Ordering-Types,
   X-Ordering-Type, Position)
   and body lines are inert.
   Pure: no socket, SQL, env or
   allocation. Routes stay in
   the entry point. */
#ifndef TEAMCHAT_API_ORDERING_TYPE_API58_H
#define TEAMCHAT_API_ORDERING_TYPE_API58_H
#include <stddef.h>
/* 1 if buf[0..len) declares an
   Ordering-Type this origin
   cannot honour (400). Absent,
   empty or invalid value is 0.
   Header block end by byte scan
   (CRLFCRLF or LFLF). NULL with
   len>0 is bad; NULL or empty
   buf is 0. */
int tc_api_ordering_type_bad_api58(
    const char *buf, size_t len);
#endif
