/* api-01: /api/wait strict since/timeout parsing.
   Absent defaults, valid values pass through (timeout clamped),
   invalid values reject instead of silently becoming 0. */
#include <assert.h>
#include <stdio.h>
#include "../src/api/wait_params.h"

int main(void)
{
    tc_wait_params p;

    /* Absent (NULL or empty): since 0, default timeout. */
    assert(tc_api_parse_wait_params(NULL, NULL, &p) == 1);
    assert(p.since == 0 && p.timeout == TC_WAIT_TIMEOUT_DEFAULT);
    assert(tc_api_parse_wait_params("", "", &p) == 1);
    assert(p.since == 0 && p.timeout == TC_WAIT_TIMEOUT_DEFAULT);

    /* Valid: exact cursor, exact timeout, leading zeros fine. */
    assert(tc_api_parse_wait_params("42", "5", &p) == 1);
    assert(p.since == 42 && p.timeout == 5);
    assert(tc_api_parse_wait_params("007", "0", &p) == 1);
    assert(p.since == 7 && p.timeout == 0);

    /* Timeout above the cap clamps, never wraps or rejects. */
    assert(tc_api_parse_wait_params("1", "999", &p) == 1);
    assert(p.timeout == TC_WAIT_TIMEOUT_MAX);
    assert(tc_api_parse_wait_params("1", "25", &p) == 1);
    assert(p.timeout == 25);

    /* One absent, one valid: the valid one still applies. */
    assert(tc_api_parse_wait_params(NULL, "3", &p) == 1);
    assert(p.since == 0 && p.timeout == 3);
    assert(tc_api_parse_wait_params("9", NULL, &p) == 1);
    assert(p.since == 9 && p.timeout == TC_WAIT_TIMEOUT_DEFAULT);

    /* Invalid since: sign, junk, space, overflow all reject. */
    assert(tc_api_parse_wait_params("-1", "5", &p) == 0);
    assert(tc_api_parse_wait_params("+1", "5", &p) == 0);
    assert(tc_api_parse_wait_params("abc", "5", &p) == 0);
    assert(tc_api_parse_wait_params("1x", "5", &p) == 0);
    assert(tc_api_parse_wait_params(" 1", "5", &p) == 0);
    assert(tc_api_parse_wait_params("99999999999999999999", "5", &p) == 0);

    /* Invalid timeout: same rejection, no silent 0 busy loop. */
    assert(tc_api_parse_wait_params("1", "-5", &p) == 0);
    assert(tc_api_parse_wait_params("1", "abc", &p) == 0);
    assert(tc_api_parse_wait_params("1", "5s", &p) == 0);
    assert(tc_api_parse_wait_params("1", "99999999999999999999", &p) == 0);

    /* NULL out rejects. */
    assert(tc_api_parse_wait_params("1", "5", NULL) == 0);

    printf("api-wait-params-ok\n");
    return 0;
}
