/* transfer_encoding: refuse any Transfer-Encoding header at the
   HTTP boundary (security-01). Pure logic, no sockets/SQLite/
   allocation, mirroring content_length beside it.

   Why: this server speaks exactly one body framing --
   Content-Length. It never implemented chunked (or any other)
   transfer coding, so a request carrying Transfer-Encoding is
   either a client we cannot truthfully read, or, worse, a
   framing disagreement: a proxy in front (ngrok) may honour
   chunked while this server honours Content-Length, or the
   reverse, and the two then disagree about where this request
   ends and the next begins. That disagreement is request
   smuggling. The only safe verdict for a framing we do not
   implement is refusal (400) before any handler runs, on any
   route, whatever the value -- identity included, since PAGE
   fetch and curl -d never send this header.

   Near-miss spellings count as present, not absent: parsers
   differ on "Transfer-Encoding : chunked" (space before the
   colon), "Transfer_Encoding: chunked" (underscore), and a
   leading space/tab (obs-fold), so treating those as "no
   header" here while a proxy treats them as the header is
   exactly the ambiguity being refused. A longer name
   (X-Transfer-Encoding, Transfer-Encoding-Extra) and the name
   inside another header's value are not this header. */
#ifndef TC_SECURITY_TRANSFER_ENCODING_H
#define TC_SECURITY_TRANSFER_ENCODING_H

#include <stddef.h>

/* 1 if the header block (request line plus headers, hlen bytes;
   need not be NUL-terminated) carries a Transfer-Encoding
   header or a near-miss spelling of one (see above), else 0.
   The request line itself is not a header. NULL/empty: 0. */
int tc_security_transfer_encoding_present(const char *headers, size_t hlen);

#endif
