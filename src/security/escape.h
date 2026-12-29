/* security/escape: pure HTML/quote escaping, single truth.
   No I/O, no allocation. PAGE and components still carry their
   own copies today; wiring them to this module is a separate
   slice (golden freeze). Until then this contract is pinned by
   tests/security_escape_test.c so the copies have one truth to
   be checked against instead of drifting apart (design-05
   parity concern, security-01 #413). */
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
