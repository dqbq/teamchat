#ifndef TC_OWNER_TOKEN_H
#define TC_OWNER_TOKEN_H

/* Owner-token guard (security-02).
 *
 * Pure module: no I/O, no allocation, no logging. Wired in
 * teamserver.c (security-01): configured token from the
 * TEAMCHAT_OWNER_TOKEN env var, presented token from the owner_token
 * form field -- never the URL, never logged. This module only decides.
 *
 * Fail-open by design when no token is configured: the PAGE posts as
 * agent "you", so rejecting "you" before a token exists would lock the
 * owner out. Empty/NULL configured token => TC_OWNER_DISABLED and the
 * caller must let the post through exactly as before. Once a valid
 * token is configured, "you" posts require a matching presented token.
 * A token that is set but invalid (too short/long, whitespace/control)
 * is a misconfiguration, not an absence: the post gate fails closed
 * for the owner name so a typo'd env value cannot silently disable
 * the protection the operator believes is on. Fix or unset the env
 * var to reopen; ordinary names are never affected.
 */

#define TC_OWNER_TOKEN_MIN 16
#define TC_OWNER_TOKEN_MAX 128

typedef enum {
    TC_OWNER_DISABLED = 0, /* no/invalid configured token (decide level;
                              post gate splits unset vs invalid) */
    TC_OWNER_ALLOW,        /* configured token matched */
    TC_OWNER_DENY          /* configured token set, presented missing/wrong */
} tc_owner_decision;

/* 1 if token is usable as a configured token (length in range, no
 * whitespace/control characters), else 0. NULL/empty => 0. */
int tc_owner_token_config_valid(const char *token);

/* Decide for one presented token against the configured token.
 * Comparison is constant-time over the full configured length, and a
 * length mismatch still scans, so timing does not reveal the prefix. */
tc_owner_decision tc_owner_token_decide(const char *configured,
                                        const char *presented);

/* Post gate for the public endpoint: 1 if this post may proceed.
 * Ordinary (non-owner) names always pass -- the token guards only the
 * owner identity ("you"), it is not a general login. Owner-name posts
 * pass when no token is configured at all (NULL/empty, fail-open, see
 * above) or the presented token matches a valid configured token; a
 * set-but-invalid configured token denies every owner-name post
 * (fail-closed misconfiguration), as does a missing or wrong
 * presented token. Coordinator/owner-role names
 * (brainGAS/owner) are rejected separately by
 * tc_security_public_post_allowed and never reach this gate. */
int tc_owner_token_post_allowed(int is_owner_name,
                                const char *configured,
                                const char *presented);

#endif
