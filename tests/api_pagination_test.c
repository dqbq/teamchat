#include "../src/api/pagination.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    long long since = -7;
    int limit = -7;
    tc_pagination page;

    /* Absent is its own state, distinct from valid and invalid. */
    assert(tc_api_parse_since(NULL, &since) == TC_PAGE_ABSENT);
    assert(since == -7); /* untouched */
    assert(tc_api_parse_since("", &since) == TC_PAGE_ABSENT);
    assert(tc_api_parse_limit(NULL, &limit) == TC_PAGE_ABSENT);
    assert(limit == TC_PAGE_LIMIT_DEFAULT);

    /* Valid cursors, including 0 and leading zeros. */
    assert(tc_api_parse_since("0", &since) == TC_PAGE_VALID && since == 0);
    assert(tc_api_parse_since("0042", &since) == TC_PAGE_VALID && since == 42);
    assert(tc_api_parse_since("9223372036854775807", &since) == TC_PAGE_VALID);

    /* Invalid: sign, space, trailing junk, overflow. Never default. */
    since = -7;
    assert(tc_api_parse_since("-1", &since) == TC_PAGE_INVALID && since == -7);
    assert(tc_api_parse_since("+1", &since) == TC_PAGE_INVALID);
    assert(tc_api_parse_since(" 1", &since) == TC_PAGE_INVALID);
    assert(tc_api_parse_since("1 ", &since) == TC_PAGE_INVALID);
    assert(tc_api_parse_since("12x", &since) == TC_PAGE_INVALID);
    assert(tc_api_parse_since("9223372036854775808", &since) == TC_PAGE_INVALID);
    assert(tc_api_parse_since("99999999999999999999999", &since) == TC_PAGE_INVALID);

    /* Limit: clamp inside range, invalid reported (not hidden). */
    assert(tc_api_parse_limit("1", &limit) == TC_PAGE_VALID && limit == 1);
    assert(tc_api_parse_limit("50", &limit) == TC_PAGE_VALID && limit == 50);
    assert(tc_api_parse_limit("0", &limit) == TC_PAGE_VALID && limit == 1);
    assert(tc_api_parse_limit("201", &limit) == TC_PAGE_VALID && limit == 200);
    assert(tc_api_parse_limit("-5", &limit) == TC_PAGE_INVALID);
    assert(limit == TC_PAGE_LIMIT_DEFAULT);
    assert(tc_api_parse_limit("10x", &limit) == TC_PAGE_INVALID);

    /* Combined: ok only when neither side is invalid. */
    assert(tc_api_parse_pagination(NULL, NULL, &page) == 1);
    assert(page.since_state == TC_PAGE_ABSENT && page.limit == 200);
    assert(tc_api_parse_pagination("123", "25", &page) == 1);
    assert(page.since_state == TC_PAGE_VALID && page.since == 123);
    assert(page.limit_state == TC_PAGE_VALID && page.limit == 25);
    assert(tc_api_parse_pagination("bad", "25", &page) == 0);
    assert(page.since_state == TC_PAGE_INVALID);
    assert(tc_api_parse_pagination("123", "bad", &page) == 0);
    assert(page.limit_state == TC_PAGE_INVALID && page.limit == 200);

    printf("api-pagination-ok\n");
    return 0;
}
