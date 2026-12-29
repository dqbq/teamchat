#include "owner_token.h"

#include <stddef.h>

static size_t tc_len(const char *s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n]) n++;
    return n;
}

int tc_owner_token_config_valid(const char *token) {
    size_t n = tc_len(token);
    if (n < TC_OWNER_TOKEN_MIN || n > TC_OWNER_TOKEN_MAX) return 0;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)token[i];
        if (c <= 0x20 || c == 0x7f) return 0;
    }
    return 1;
}

tc_owner_decision tc_owner_token_decide(const char *configured,
                                        const char *presented) {
    if (!tc_owner_token_config_valid(configured)) return TC_OWNER_DISABLED;
    size_t clen = tc_len(configured);
    size_t plen = tc_len(presented);
    /* Constant-time: always scan the full configured length; fold the
     * length difference into the accumulator instead of returning early. */
    unsigned int diff = (unsigned int)(clen ^ plen);
    for (size_t i = 0; i < clen; i++) {
        unsigned char p = (presented && i < plen)
                              ? (unsigned char)presented[i]
                              : 0;
        diff |= (unsigned int)((unsigned char)configured[i] ^ p);
    }
    return diff == 0 ? TC_OWNER_ALLOW : TC_OWNER_DENY;
}

int tc_owner_token_post_allowed(int is_owner_name,
                                const char *configured,
                                const char *presented) {
    if (!is_owner_name) return 1;
    return tc_owner_token_decide(configured, presented) != TC_OWNER_DENY;
}
