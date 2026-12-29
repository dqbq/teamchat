/* content_length: strict Content-Length verdict for the HTTP
   boundary (security-02). Pure logic, no sockets/SQLite/allocation.

   Why strict: the old inline parser took the LAST duplicate
   header, ignored trailing junk ("5abc" parsed as 5), and a
   malformed value fell through as "complete", so a POST with an
   invalid or missing Content-Length parsed whatever body bytes
   happened to arrive in the first packet. Ambiguous length is
   how request-smuggling starts and how posts silently vanish;
   here ambiguity is one explicit verdict the server refuses
   truthfully (400), never a guess. This is length integrity
   only -- it is not authentication and claims nothing about
   who sent the request. */
#ifndef TC_SECURITY_CONTENT_LENGTH_H
#define TC_SECURITY_CONTENT_LENGTH_H

#include <stddef.h>

/* Values above this saturate to TC_SECURITY_CL_SATURATED so the
   caller can answer 413 without overflow games; the digits are
   still validated to the end of the line. */
#define TC_SECURITY_CL_SATURATED 1000001L

/* Scan a header block (request line plus headers, hlen bytes;
   need not be NUL-terminated) for Content-Length:
     >= 0  declared length (saturating, see above)
       -1  header absent
       -2  header present but invalid: empty value, sign, any
           non-digit junk after optional space/tab padding, or
           duplicate headers whose values differ.
   Identical duplicates are accepted (some proxies repeat the
   header verbatim); differing duplicates are ambiguous and
   invalid. The name match is ASCII case-insensitive and must
   be followed immediately by ':' at a line start -- a name
   inside another header's value, or with a space before the
   colon, is not a Content-Length header. NULL/empty: -1. */
long tc_security_content_length(const char *headers, size_t hlen);

#endif
