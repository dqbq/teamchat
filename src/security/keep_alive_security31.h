/* keep_alive_security31: refuse a legacy
   standalone Keep-Alive field at the HTTP
   boundary (security-31). Pure logic, no
   I/O, no allocation, mirroring
   proxy_connection_security30.

   Why: Connection: keep-alive (a token
   security-29 bounds) is not the same as
   the standalone Keep-Alive field, the
   pre-HTTP/1.1 hop-by-hop parameter field
   (timeout=..., max=...) old clients sent
   to negotiate how long a connection may
   be reused and for how many requests.
   This server ignores it, but a layer in
   front (ngrok, a corporate proxy) may
   honour its timeout/max and hold or
   reuse the connection on terms this
   handler never agreed, desyncing which
   request a reused connection carries.
   No legal client of this fetch-only POST
   sends it: browsers, curl, the CLI and
   non-browser agents state persistence, if
   at all, as the Connection token, never
   as standalone parameters.

   The only legal shape: no Keep-Alive
   field at all. Any field -- timeout/max
   parameters, empty, duplicate, or junk
   -- is refused. Connection itself stays
   security-29's and is not judged here.

   Header block only: the blank line ends
   it and the body is never scanned, so a
   "Keep-Alive:" line inside a posted body
   is inert. Wired only on POST /api/post;
   reads keep their existing contract.
   Forged-claim refusal only -- a direct
   non-browser client sends no field and
   can still claim any unreserved name, so
   exact-name "you" impersonation remains
   token-dependent and unsolved here. */
#ifndef TC_SECURITY_KEEP_ALIVE_SECURITY31_H
#define TC_SECURITY_KEEP_ALIVE_SECURITY31_H

#include <stddef.h>

/* 1 if the header block in buf[0..len)
   carries any Keep-Alive field at all,
   whatever its value, duplicates too.
   Absent is 0. len is the whole received
   request, need not be NUL-terminated; the
   header block end is located by byte scan
   (CRLFCRLF or LFLF, whichever ends
   first), and with no terminator the whole
   buffer is treated as header block. NULL
   with len>0 is bad (unverifiable);
   NULL/empty is 0 (request_line refuses an
   empty read first). */
int tc_security31_keep_alive_bad(
    const char *buf, size_t len);

#endif
