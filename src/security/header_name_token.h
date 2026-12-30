/* header_name_token: refuse a header field name that is not
   a token at the HTTP boundary (security-06). Pure logic, no
   sockets/SQLite/allocation, mirroring header_field_line,
   header_name_pad, header_fold and header_bytes beside it.

   Why: a field line is field-name ":" field-value and the
   field-name is a token -- one or more tchar bytes (RFC 9110:
   ALPHA / DIGIT / "!" / "#" / "$" / "%" / "&" / "'" / "*" /
   "+" / "-" / "." / "^" / "_" / "`" / "|" / "~"). The
   neighbouring guards refuse control bytes in the line
   (header_bytes), a leading SP/HTAB (header_fold), SP/HTAB
   immediately before the colon (header_name_pad) and a line
   with no colon or an empty name (header_field_line) -- but a
   name carrying other non-token bytes still passed all four:
   "Bad Name: x" (SP inside the name, not before the colon),
   "X@Y: x", "X(Y): x", obs-text bytes in the name. This
   server's line-start scans silently skip such a line while
   a proxy in front (ngrok) may reject the request, drop the
   line, or normalise the name into a header this server
   never saw. Two parsers disagreeing about what the header
   block contains is the smuggling shape the neighbouring
   guards refuse. No browser, curl, or PAGE fetch sends a
   non-token field name, so the only safe verdict is refusal
   (400) before any handler runs, on any route.

   Scope is the header block only: the blank line ends it,
   the request line is left to route_guard, and the body is
   never scanned. Only the bytes before the first colon of a
   line are the name; value bytes are never judged here. A
   line with no colon carries no name to judge and stays
   header_field_line's verdict. This is header-shape
   integrity only -- it is not authentication and claims
   nothing about who sent the request; owner impersonation
   remains unsolved. */
#ifndef TC_SECURITY_HEADER_NAME_TOKEN_H
#define TC_SECURITY_HEADER_NAME_TOKEN_H

#include <stddef.h>

/* 1 if any header line in buf[0..len) has a field name (the
   bytes before its first colon) that is empty or contains a
   non-tchar byte, else 0. Lines with no colon are not this
   guard's verdict. len is the whole received request, need
   not be NUL-terminated; the header block end is located by
   byte scan (CRLFCRLF or LFLF, whichever ends first), and
   with no terminator the whole buffer is treated as header
   block. The request line itself is not a header. NULL with
   len>0 is bad (unverifiable); NULL/empty is 0. */
int tc_security_header_name_token_bad(const char *buf, size_t len);

#endif
