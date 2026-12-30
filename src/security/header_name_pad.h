/* header_name_pad: refuse whitespace between a header field
   name and its colon at the HTTP boundary (security-04). Pure
   logic, no sockets/SQLite/allocation, mirroring header_fold
   and header_bytes beside it.

   Why: RFC 9112 requires a server to reject a field line with
   whitespace between the field name and the colon ("Content-
   Length : 5"), because parsers disagree about it: some trim
   the pad and honour the header, others treat the whole line
   as junk. This server is in the second camp -- its line-start
   scans (content_length) require the colon immediately after
   the name, a shape pinned by security_content_length_test --
   while a proxy in front (ngrok) may be in the first. Two
   parsers disagreeing about whether a framing header exists
   is the smuggling shape the neighbouring guards refuse for
   Transfer-Encoding, control bytes and obs-fold. Transfer-
   Encoding already refuses its own padded spelling; this
   guard closes the same hole for every other name, Content-
   Length above all. No browser, curl, or PAGE fetch pads a
   field name, so the only safe verdict is refusal (400)
   before any handler runs, on any route.

   Scope is the first colon of each header line only: SP/HTAB
   after that colon (the value, which may itself contain
   " : ") stays legal, a header line with no colon is not
   this guard's verdict, the request line is left to
   route_guard, and the body is never scanned. This is
   header-shape integrity only -- it is not authentication
   and claims nothing about who sent the request; owner
   impersonation remains unsolved. */
#ifndef TC_SECURITY_HEADER_NAME_PAD_H
#define TC_SECURITY_HEADER_NAME_PAD_H

#include <stddef.h>

/* 1 if any header line in buf[0..len) has SP or HTAB
   immediately before its first colon (whitespace between
   field name and colon), else 0. len is the whole received
   request, need not be NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the whole buffer is treated
   as header block. The request line itself is not a header.
   NULL with len>0 is bad (unverifiable); NULL/empty is 0. */
int tc_security_header_name_pad_present(const char *buf, size_t len);

#endif
