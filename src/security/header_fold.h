/* header_fold: refuse obs-fold header continuation lines at the
   HTTP boundary (security-03). Pure logic, no sockets/SQLite/
   allocation, mirroring header_bytes beside it.

   Why: a header line beginning with SP/HTAB is the obsolete
   line-folding shape (RFC 9112 obs-fold): some parsers unfold
   it into the previous header's value, others treat it as a
   separate (junk or new) header, and this server's line-start
   scans (Content-Length, Transfer-Encoding) simply do not see
   a name hidden behind leading pad. Two parsers disagreeing
   about the same header block is the smuggling shape the
   neighbouring guards refuse for framing and control bytes --
   e.g. a folded continuation can change what a proxy thinks
   Content-Length says while this server reads the unfolded
   first line only. No browser, curl, or PAGE fetch folds a
   header, so the only safe verdict is refusal (400) before any
   handler runs, on any route.

   Scope is header lines only: SP/HTAB inside a header value
   stays legal, the request line is left to route_guard, and
   the body is never scanned (a body line may start with a
   space; message text is the form layer's business). This is
   header-shape integrity only -- it is not authentication and
   claims nothing about who sent the request; owner
   impersonation remains unsolved. */
#ifndef TC_SECURITY_HEADER_FOLD_H
#define TC_SECURITY_HEADER_FOLD_H

#include <stddef.h>

/* 1 if any header line in buf[0..len) begins with SP or HTAB
   (obs-fold continuation), else 0. len is the whole received
   request, need not be NUL-terminated; the header block end is
   located by byte scan (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the whole buffer is treated
   as header block. The request line itself is not a header.
   NULL with len>0 is bad (unverifiable); NULL/empty is 0. */
int tc_security_header_fold_present(const char *buf, size_t len);

#endif
