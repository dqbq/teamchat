#include "pagination.h"
#include <limits.h>
#include <stddef.h>

/* Digits only: no sign, no whitespace, no trailing junk.
   Overflow is INVALID, never a silent wrap or clamp. */
static tc_page_state parse_unsigned(const char *value, long long *out)
{
    if (!value || !value[0]) return TC_PAGE_ABSENT;
    long long n = 0;
    for (const char *p = value; *p; p++) {
        if (*p < '0' || *p > '9') return TC_PAGE_INVALID;
        int digit = *p - '0';
        if (n > (LLONG_MAX - digit) / 10) return TC_PAGE_INVALID;
        n = n * 10 + digit;
    }
    if (out) *out = n;
    return TC_PAGE_VALID;
}

tc_page_state tc_api_parse_since(const char *value, long long *out)
{
    return parse_unsigned(value, out);
}

tc_page_state tc_api_parse_limit(const char *value, int *out)
{
    long long n = 0;
    tc_page_state state = parse_unsigned(value, &n);
    int limit = TC_PAGE_LIMIT_DEFAULT;
    if (state == TC_PAGE_VALID) {
        if (n < TC_PAGE_LIMIT_MIN) limit = TC_PAGE_LIMIT_MIN;
        else if (n > TC_PAGE_LIMIT_MAX) limit = TC_PAGE_LIMIT_MAX;
        else limit = (int)n;
    }
    if (out) *out = limit;
    return state;
}

int tc_api_parse_pagination(const char *since_value,
                            const char *limit_value,
                            tc_pagination *out)
{
    if (!out) return 0;
    out->since = 0;
    out->since_state = tc_api_parse_since(since_value, &out->since);
    out->limit_state = tc_api_parse_limit(limit_value, &out->limit);
    return out->since_state != TC_PAGE_INVALID &&
           out->limit_state != TC_PAGE_INVALID;
}
