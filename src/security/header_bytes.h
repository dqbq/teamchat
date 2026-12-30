/* header_bytes: refuse control bytes in HTTP header lines
   (security-02). Pure logic, no sockets/SQLite/allocation,
   mirroring content_length and transfer_encoding beside it.

   Why: the dispatch path reads the request buffer as a C
   string (strstr/strchr), so a NUL inside a header value
   silently truncates what this server sees, while a proxy in
   front (ngrok) sees the whole header block -- two parsers
   disagreeing about the same request is the smuggling shape
   the neighbouring guards refuse for framing. The other C0
   controls are the same ambiguity in miniature: VT/FF are
   whitespace to some parsers and junk to others, a bare CR
   (not followed by LF) is a line ending to some parsers and
   value bytes to others, and DEL has no business in a header
   at all. No browser, curl, or PAGE fetch sends any of them,
   so the only safe verdict is refusal (400) before any
   handler runs, on any route.

   Scope is header lines only. The request line is left to
   route_guard, whose pinned verdict for raw control bytes in
   the path is 404 (tests/api01_route_guard_edge.py), and the
   body is never scanned: message text is the form layer's
   business, not this guard's. HTAB stays legal (header values
   may carry it), CR is legal only as part of CRLF, and bytes
   >= 0x80 stay legal (obs-text / UTF-8 header values). This
   is byte integrity only -- it is not authentication and
   claims nothing about who sent the request; owner
   impersonation remains unsolved. */
#ifndef TC_SECURITY_HEADER_BYTES_H
#define TC_SECURITY_HEADER_BYTES_H

#include <stddef.h>

/* 1 if the header lines of the request in buf[0..len) carry a
   forbidden byte (see above), else 0. len is the whole
   received request, need not be NUL-terminated -- indeed a
   NUL in a header is exactly what this finds, so the header
   block end is located by byte scan, never by string search.
   Only up to the header terminator (CRLFCRLF or LFLF,
   whichever ends first) is scanned; with no terminator the
   whole buffer is treated as header block. NULL with len>0
   is bad (unverifiable); NULL/empty is 0. */
int tc_security_header_bytes_bad(const char *buf, size_t len);

#endif
