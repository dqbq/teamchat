/* api module: pure /api/wait query-value parsing (api-01).
   No socket, no SQL, no server wiring: callers pass the raw query
   values (or NULL when a parameter is absent) and get either a
   usable long-poll plan or a rejection.

   This is the same strict contract /api/messages already uses for
   since/limit (api-02 pagination, upgrade-lab #515/#532): absent,
   valid and invalid are distinct. The old wait handler used
   atol/atoi, so since=-1 or since=abc silently became 0 and
   resent the whole history, and timeout=abc silently became 0
   and turned a long poll into a busy loop. Invalid now rejects
   so the caller can answer 400 instead of guessing. */
#ifndef TEAMCHAT_API_WAIT_PARAMS_H
#define TEAMCHAT_API_WAIT_PARAMS_H

#define TC_WAIT_TIMEOUT_DEFAULT 20
#define TC_WAIT_TIMEOUT_MAX 25

typedef struct {
    long long since; /* cursor: only messages with id > since;
                        0 when the parameter is absent */
    int timeout;     /* seconds to wait, clamped to
                        [0, TC_WAIT_TIMEOUT_MAX];
                        TC_WAIT_TIMEOUT_DEFAULT when absent */
} tc_wait_params;

/* Parse both values together. Returns 1 and fills *out when
   neither value is invalid; returns 0 on invalid input (sign,
   space, junk, or overflow) or a NULL out, leaving the caller
   to reject the request. An empty value counts as absent,
   matching tc_api_parse_since. */
int tc_api_parse_wait_params(const char *since_value,
                             const char *timeout_value,
                             tc_wait_params *out);

#endif
