#include "wait_params.h"
#include "pagination.h"
#include <stddef.h>

int tc_api_parse_wait_params(const char *since_value,
                             const char *timeout_value,
                             tc_wait_params *out)
{
    if (!out) return 0;
    long long since = 0;
    tc_page_state since_state = tc_api_parse_since(since_value, &since);
    if (since_state == TC_PAGE_INVALID) return 0;

    long long timeout = TC_WAIT_TIMEOUT_DEFAULT;
    tc_page_state timeout_state =
        tc_api_parse_since(timeout_value, &timeout);
    if (timeout_state == TC_PAGE_INVALID) return 0;
    if (timeout_state == TC_PAGE_ABSENT)
        timeout = TC_WAIT_TIMEOUT_DEFAULT;
    else if (timeout > TC_WAIT_TIMEOUT_MAX)
        timeout = TC_WAIT_TIMEOUT_MAX;

    out->since = since;
    out->timeout = (int)timeout;
    return 1;
}
