/* connection_security29: refuse a
   Connection field naming anything but a
   benign hop-by-hop token at the HTTP
   boundary (security-29). Pure logic, no
   I/O, no allocation, mirroring
   method_override_security28.

   Why: Connection lists the hop-by-hop
   fields an intermediary must strip
   before forwarding, so a POST naming
   Authorization, Cookie, an owner-token
   field, Host, Content-Length or
   Transfer-Encoding there asks some
   layer in front of this server to
   delete or desync exactly the fields
   this handler judges by, while this
   server itself ignores the list and
   would serve a different request than
   that layer forwarded. No legal client
   of this fetch-only POST names a field
   there: browsers, curl, the CLI and
   non-browser agents send at most the
   connection-management tokens below.

   The only legal shapes: no Connection
   field at all, or one or more fields
   whose comma-separated tokens are each
   exactly one of keep-alive, close,
   upgrade or te (ASCII case-insensitive,
   optional whitespace around tokens and
   commas), with no token repeated
   within or across fields. Any other
   token -- a sensitive field name, an
   unknown word, Connection itself --
   and any empty value, empty list
   element or non-token byte is refused.
   Proxy-Connection is a different field
   and is not judged here.

   Header block only: the blank line ends
   it and the body is never scanned, so a
   "Connection:" line inside a posted
   body is inert. Wired only on
   POST /api/post; reads keep their
   existing contract. Forged-claim refusal
   only -- a direct non-browser client
   sends a benign token and can still
   claim any unreserved name, so
   exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_CONNECTION_SECURITY29_H
#define TC_SECURITY_CONNECTION_SECURITY29_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries a Connection field naming any
   token other than keep-alive, close,
   upgrade or te, a repeated token, an
   empty value or list element, or a
   non-token byte. Absent, and benign
   token lists, are 0. len is the whole
   received request, need not be
   NUL-terminated; the header block end
   is located by byte scan (CRLFCRLF or
   LFLF, whichever ends first), and with
   no terminator the whole buffer is
   treated as header block. NULL with
   len>0 is bad (unverifiable);
   NULL/empty is 0 (request_line refuses
   an empty read first). */
int tc_security29_connection_bad(
    const char *buf, size_t len);

#endif
