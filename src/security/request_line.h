/* request_line: refuse a malformed HTTP request line at the
   boundary (security-07). Pure logic, no I/O, no SQLite,
   no allocation, mirroring header_name_token, header_field_line,
   header_name_pad, header_fold and header_bytes beside it.

   Why: the neighbouring guards judge the header block, and
   route_guard judges method/target against the route table,
   but nothing judged the request line's own shape.
   parse_request_line splits on the first two SP bytes and
   never looks at the rest, so "GET /api/rooms GARBAGE",
   "GET /api/rooms" (no version at all), "GET /api/rooms
   HTTP/9.9" and a line with a fourth token all served -- and
   a POST in any of those shapes landed -- while a proxy in
   front (ngrok) may reject the same line, or normalise it
   into a request this server never saw. Two parsers
   disagreeing about what the request is, is the smuggling
   shape the neighbouring guards refuse for headers. No
   browser, curl, or PAGE fetch sends anything but
   "METHOD SP TARGET SP HTTP/1.1", so the only safe verdict
   for any other shape is refusal (400) before any handler
   runs, on any route.

   The one legal shape: exactly three SP-separated tokens on
   the first line -- a non-empty method, a non-empty target,
   and a version that is exactly "HTTP/1.0" or "HTTP/1.1" --
   ended by CRLF or LF. Single SP separators only: a doubled
   SP makes an empty token or a version with a leading SP,
   and HTAB separators leave the line without its two SPs,
   so both are refused by the same check. HTTP/1.0 stays
   legal for simple clients; HTTP/2 and later never arrive
   in this form on a plain connection (a proxy speaks
   1.1 to
   this server), so they are refused, not guessed at.

   Scope is the first line only: header lines keep their own
   guards and the body is never scanned. Method and target
   bytes are deliberately NOT judged here -- a wrong or
   oversized method keeps route_guard's pinned 405, an
   unknown, aliased or control-byte target keeps its pinned
   404, and absolute-form or "*" targets keep today's
   verdict. This guard answers only "is this a request line
   at all", never "is this route allowed". That is shape
   integrity only -- it is not authentication and claims
   nothing about who sent the request; owner impersonation
   remains unsolved. */
#ifndef TC_SECURITY_REQUEST_LINE_H
#define TC_SECURITY_REQUEST_LINE_H

#include <stddef.h>

/* 1 if the first line of buf[0..len) is not exactly
   METHOD SP TARGET SP ("HTTP/1.0" | "HTTP/1.1") ended by
   CRLF or LF, else 0. len is the whole received request,
   need not be NUL-terminated; only the first line is
   scanned, by byte count, so an embedded NUL cannot hide
   the line ending. A buffer with no LF at all carries no
   complete request line and is bad. NULL or empty is bad
   (no line to judge, and the caller never dispatches an
   empty read). */
int tc_security_request_line_bad(const char *buf, size_t len);

#endif
