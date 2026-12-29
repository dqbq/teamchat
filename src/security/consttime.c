/* consttime implementation: see consttime.h. No early exit on a
   differing byte; every reference byte is always visited. */
#include "consttime.h"

#include <stddef.h>

static size_t tc_len(const char *s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}

int tc_consttime_equal(const char *reference, const char *presented) {
    size_t rlen = tc_len(reference);
    size_t plen = tc_len(presented);
    /* Fold length difference in instead of returning early; the
       size_t accumulator cannot truncate a huge presented length
       into a false match the way a narrower type could. */
    size_t diff = rlen ^ plen;
    for (size_t i = 0; i < rlen; i++) {
        unsigned char p = (presented && i < plen)
                              ? (unsigned char)presented[i]
                              : 0;
        diff |= (size_t)((unsigned char)reference[i] ^ p);
    }
    /* Empty/NULL reference: rlen == 0, and diff == plen; force
       fail-closed even when both sides are empty/NULL. */
    if (rlen == 0) diff |= 1;
    return diff == 0;
}
