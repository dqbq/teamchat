/* host_header: refuse a missing, duplicate or empty Host
   field at the HTTP boundary (security-08). Pure logic, no
   sockets/SQLite/allocation, mirroring request_line and the
   header guards beside it.

   Why: RFC 9112 requires exactly one Host field line with a
   non-empty value on HTTP/1.1, and a server must answer 400
   to a missing, duplicate or invalid one. Nothing here judged
   it: an HTTP/1.1 request with no Host, two Host lines naming
   different authorities, or an empty Host all served -- and a
   POST in those shapes landed -- while a proxy in front
   (ngrok) routes and authorises by the Host it sees, or
   rejects the request outright. Two parsers disagreeing about
   which authority a request addresses is the smuggling /
   cache-poisoning shape the neighbouring guards refuse for
   the rest of the header block. No browser, curl, or PAGE
   fetch sends HTTP/1.1 without exactly one Host, so the only
   safe verdict for any other shape is refusal (400) before
   any handler runs, on any route.

   HTTP/1.0 predates Host, so absence stays legal there (the
   request_line guard keeps 1.0 for simple clients); a
   duplicate or empty Host is refused on either version,
   because the ambiguity is the same. The field name match is
   ASCII case-insensitive and exact: "X-Host" or "Hostname"
   is not Host and does not satisfy the requirement. The
   value, after trimming surrounding SP/HTAB, must be
   non-empty and carry no SP/HTAB inside it ("a b" is not an
   authority). Deeper authority grammar (port range, IPv6
   brackets, percent-encoding) is deliberately not judged:
   this server serves one authority, so only the count and
   emptiness can make parsers disagree here.

   Scope is the header block only: the blank line ends it and
   the body is never scanned, so a "Host:" line inside a
   posted body neither satisfies nor duplicates the field. A
   request line whose version is neither HTTP/1.0 nor
   HTTP/1.1 is not this guard's verdict (request_line refuses
   it first). This is header-shape integrity only -- it is
   not authentication and claims nothing about who sent the
   request; owner impersonation remains unsolved. */
#ifndef TC_SECURITY_HOST_HEADER_H
#define TC_SECURITY_HOST_HEADER_H

#include <stddef.h>

/* 1 if the header block in buf[0..len) carries a Host field
   this server must refuse: on HTTP/1.1 anything but exactly
   one Host with a non-empty, whitespace-free value; on
   HTTP/1.0 a duplicate or empty/whitespace-bearing Host.
   len is the whole received request, need not be
   NUL-terminated; the header block end is located by byte
   scan (CRLFCRLF or LFLF, whichever ends first), and with
   no terminator the whole buffer is treated as header
   block. NULL with len>0 is bad (unverifiable); NULL/empty
   is 0 (request_line refuses an empty read first). */
int tc_security_host_header_bad(const char *buf, size_t len);

#endif
