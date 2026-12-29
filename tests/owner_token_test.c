#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/security/owner_token.h"

int main(void) {
    const char *tok = "correct-horse-battery-staple-42";

    /* No token configured: disabled/fail-open, owner never locked out. */
    assert(tc_owner_token_decide(NULL, NULL) == TC_OWNER_DISABLED);
    assert(tc_owner_token_decide("", "anything") == TC_OWNER_DISABLED);
    assert(tc_owner_token_decide("short", "short") == TC_OWNER_DISABLED);

    /* Config validity: length bounds, no whitespace/control. */
    assert(tc_owner_token_config_valid(tok) == 1);
    assert(tc_owner_token_config_valid("123456789012345") == 0);  /* 15 */
    assert(tc_owner_token_config_valid("1234567890123456") == 1); /* 16 */
    assert(tc_owner_token_config_valid("has space in it ok?") == 0);
    assert(tc_owner_token_config_valid("tab\tinside-token-xx") == 0);
    char big[TC_OWNER_TOKEN_MAX + 2];
    memset(big, 'a', sizeof big - 1);
    big[sizeof big - 1] = 0;
    assert(tc_owner_token_config_valid(big) == 0); /* 129 > max */

    /* Configured: exact match allows, everything else denies. */
    assert(tc_owner_token_decide(tok, tok) == TC_OWNER_ALLOW);
    assert(tc_owner_token_decide(tok, NULL) == TC_OWNER_DENY);
    assert(tc_owner_token_decide(tok, "") == TC_OWNER_DENY);
    assert(tc_owner_token_decide(tok, "correct-horse-battery-staple-43")
           == TC_OWNER_DENY);
    assert(tc_owner_token_decide(tok, "correct-horse-battery-staple-4")
           == TC_OWNER_DENY);
    assert(tc_owner_token_decide(tok, "correct-horse-battery-staple-42x")
           == TC_OWNER_DENY);
    assert(tc_owner_token_decide(tok, "xorrect-horse-battery-staple-42")
           == TC_OWNER_DENY);

    printf("owner-token-ok\n");
    return 0;
}
