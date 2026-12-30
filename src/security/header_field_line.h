/* header_field_line: refuse a header-block line that is not a
   field line at all at the HTTP boundary (security-05). Pure
   logic, no sockets/SQLite/allocation, mirroring header_fold,
   header_bytes and header_name_pad beside it.

   Why: a field line is field-name ":" field-value (RFC 9112).
   A non-empty header line with no colon, or with the colon as
   its very first byte (empty field name), is not a field line.
   This server's line-start scans silently skip such a line,
   while a proxy in front (ngrok) may reject the request, drop
   the line, or -- worse -- read a junk line such as a second
   request line as the start of a new request. Two parsers
   disagreeing about what the header block contains is the
   smuggling shape the neighbouring guards refuse for
   Transfer-Encoding, control bytes, obs-fold and padded field
   names; header_name_pad explicitly leaves the no-colon and
   colon-at-start shapes to another guard, and this is it. No
   browser, curl, or PAGE fetch sends a colon-less header line,
   so the only safe verdict is refusal (400) before any
   handler runs, on any route.

   Scope is the header block only: the blank line ends it, the
   request line is left to route_guard, and the body is never
   scanned. A line whose first colon comes after a non-empty
   name is a field line for this guard whatever the name or
   value bytes are -- pad before that colon stays
   header_name_pad's verdict, a leading SP/HTAB stays
   header_fold's, and control bytes stay header_bytes'. This
   is header-shape integrity only -- it is not authentication
   and claims nothing about who sent the request; owner
   impersonation remains unsolved. */
#ifndef TC_SECURITY_HEADER_FIELD_LINE_H
#define TC_SECURITY_HEADER_FIELD_LINE_H

#include <stddef.h>

/* 1 if any non-empty header line in buf[0..len) has no colon
   or has its first colon at the line start (empty field
   name), else 0. len is the whole received request, need not
   be NUL-terminated; the header block end is located by byte
   scan (CRLFCRLF or LFLF, whichever ends first), and with no
   terminator the whole buffer is treated as header block. The
   request line itself is not a header. NULL with len>0 is bad
   (unverifiable); NULL/empty is 0. */
int tc_security_header_field_line_bad(const char *buf, size_t len);

#endif
