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

    /* Post gate: token guards only the owner name. */
    assert(tc_owner_token_post_allowed(0, tok, NULL) == 1);
    assert(tc_owner_token_post_allowed(0, tok, "wrong") == 1);
    assert(tc_owner_token_post_allowed(1, NULL, NULL) == 1); /* fail-open */
    assert(tc_owner_token_post_allowed(1, "", NULL) == 1);
    /* Set-but-invalid config fails closed: a typo'd env token must
       not silently disable the gate. Even presenting the same invalid
       string does not open it; ordinary names stay unaffected. */
    assert(tc_owner_token_post_allowed(1, "short", NULL) == 0);
    assert(tc_owner_token_post_allowed(1, "short", "short") == 0);
    assert(tc_owner_token_post_allowed(1, "has space in it ok?", NULL) == 0);
    assert(tc_owner_token_post_allowed(0, "short", NULL) == 1);
    assert(tc_owner_token_post_allowed(1, tok, tok) == 1);
    assert(tc_owner_token_post_allowed(1, tok, NULL) == 0);
    assert(tc_owner_token_post_allowed(1, tok, "") == 0);
    assert(tc_owner_token_post_allowed(1, tok, "wrong-token-value-xx") == 0);

    printf("owner-token-ok\n");
    return 0;
}
