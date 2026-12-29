/* consttime: constant-time string equality for secret comparison
   (security-01). Pure logic, no I/O/allocation/logging.

   The owner-token gate already compared inline without early exit
   (owner_token.c); this module is that comparison as one reusable,
   directly testable truth, so the next secret check cannot quietly
   reintroduce strcmp's prefix timing leak. Behaviour of the gate
   is unchanged: same accept/reject outcomes, unset-token fail-open
   stays in owner_token.c, no token is invented or stored here. */
#ifndef TC_SECURITY_CONSTTIME_H
#define TC_SECURITY_CONSTTIME_H

/* 1 iff reference and presented are byte-identical non-empty
   strings, else 0. NULL on either side and empty reference fail
   closed (an absent secret never "matches" an absent guess).
 *
 * Timing contract: the scan always runs over the full reference
 * length and folds the length difference into the accumulator, so
 * for a fixed reference the work does not depend on where (or
 * whether) presented first differs, nor on presented being
 * shorter/longer. Reference length itself is not hidden -- callers
 * must not treat length as secret (owner tokens are 16..128).
 * This is a best-effort source-level guarantee, not a proof
 * against compiler/cache side channels. */
int tc_consttime_equal(const char *reference, const char *presented);

#endif
