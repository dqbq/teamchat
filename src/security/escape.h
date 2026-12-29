/* security/escape: pure HTML/quote escaping, single truth.
   No I/O, no allocation. PAGE is wired to this module: its JS
   esc() definition lives in escape_js.h beside this header and
   teamserver.c splices it into PAGE unchanged (golden freeze).
   UI components still carry their own copies; wiring those is
   their owners' slice. tests/security_escape_test.c pins this
   contract and the C/JS entity parity so the copies cannot
   drift apart silently (design-05 parity concern, #413). */
#ifndef TC_SECURITY_ESCAPE_H
#define TC_SECURITY_ESCAPE_H

#include <stddef.h>

/* Escape src for HTML text and double/single-quoted attribute
   contexts: & -> &amp;  < -> &lt;  > -> &gt;
            " -> &quot; ' -> &#39;
   Every other byte passes through unchanged (UTF-8 safe: the
   escaped bytes are ASCII and never occur inside a multibyte
   sequence).

   snprintf-style contract:
   - Returns the full escaped length, excluding the NUL, even
     when dst is too small (or NULL with cap 0, measure-only).
   - When dst != NULL and cap > 0, dst is always NUL-terminated.
   - Truncation never splits an entity: an entity that does not
     fit whole (plus NUL) is omitted entirely, so truncated
     output is still valid, safe HTML -- never a partial "&am"
     that a browser might reinterpret.
   - src == NULL is treated as the empty string. */
size_t tc_escape_html(char *dst, size_t cap, const char *src);

#endif
