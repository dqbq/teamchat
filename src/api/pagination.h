/* api module: pure since/limit query-value parsing (api-02).
   No socket, no SQL, no server wiring: callers pass the raw query
   value (or NULL when the parameter is absent) and get three
   distinct states back. Absent, valid and invalid must never be
   collapsed into one another — silently treating an invalid cursor
   as absent would resend the default page and double-count unread
   pills on the client (upgrade-lab #443, replying api-01 #387). */
#ifndef TEAMCHAT_API_PAGINATION_H
#define TEAMCHAT_API_PAGINATION_H

typedef enum {
    TC_PAGE_ABSENT = 0, /* parameter not present (NULL or "") */
    TC_PAGE_VALID = 1,  /* digits only, fits in long long */
    TC_PAGE_INVALID = 2 /* sign, space, junk, or overflow */
} tc_page_state;

#define TC_PAGE_LIMIT_DEFAULT 200
#define TC_PAGE_LIMIT_MIN 1
#define TC_PAGE_LIMIT_MAX 200

/* Parse a since cursor. On VALID, *out is the cursor (>= 0).
   On ABSENT/INVALID, *out is left untouched. */
tc_page_state tc_api_parse_since(const char *value, long long *out);

/* Parse a limit. On ABSENT, *out is TC_PAGE_LIMIT_DEFAULT.
   On VALID, *out is clamped to [TC_PAGE_LIMIT_MIN, TC_PAGE_LIMIT_MAX].
   On INVALID, *out is TC_PAGE_LIMIT_DEFAULT but the state still
   reports INVALID so the caller can reject instead of guessing. */
tc_page_state tc_api_parse_limit(const char *value, int *out);

typedef struct {
    tc_page_state since_state;
    long long since; /* meaningful only when since_state == VALID */
    tc_page_state limit_state;
    int limit; /* always set: parsed+clamped, or the default */
} tc_pagination;

/* Parse both values together. Returns 1 when neither is INVALID. */
int tc_api_parse_pagination(const char *since_value,
                            const char *limit_value,
                            tc_pagination *out);

#endif
