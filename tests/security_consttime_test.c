/* consttime unit test (security-01): equality outcomes for the
   constant-time compare owner_token.c now delegates to. Timing
   itself is not asserted (not measurable reliably in CI); these
   pin the accept/reject contract the gate depends on, including
   fail-closed empty/NULL and prefix/suffix near-misses. */
#include <stdio.h>
#include "../src/security/consttime.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

int main(void) {
  const char *tok = "correct-horse-battery-staple-42";

  /* Exact match only. */
  CHECK(tc_consttime_equal(tok, tok));
  CHECK(tc_consttime_equal("a", "a"));
  CHECK(tc_consttime_equal("0123456789abcdef", "0123456789abcdef"));

  /* Near misses: first byte, last byte, case, prefix, suffix. */
  CHECK(!tc_consttime_equal(tok, "xorrect-horse-battery-staple-42"));
  CHECK(!tc_consttime_equal(tok, "correct-horse-battery-staple-43"));
  CHECK(!tc_consttime_equal(tok, "Correct-horse-battery-staple-42"));
  CHECK(!tc_consttime_equal(tok, "correct-horse-battery-staple-4"));
  CHECK(!tc_consttime_equal(tok, "correct-horse-battery-staple-42x"));
  CHECK(!tc_consttime_equal("abc", "abd"));
  CHECK(!tc_consttime_equal("abc", "abcd"));
  CHECK(!tc_consttime_equal("abcd", "abc"));

  /* Fail closed: absent/empty never matches, even itself. */
  CHECK(!tc_consttime_equal(NULL, NULL));
  CHECK(!tc_consttime_equal(NULL, tok));
  CHECK(!tc_consttime_equal(tok, NULL));
  CHECK(!tc_consttime_equal("", ""));
  CHECK(!tc_consttime_equal("", tok));
  CHECK(!tc_consttime_equal(tok, ""));

  if (fails) { printf("security-consttime FAIL %d\n", fails); return 1; }
  printf("security-consttime-ok\n");
  return 0;
}
