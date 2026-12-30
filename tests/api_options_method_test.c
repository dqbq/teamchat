/* api-14: OPTIONS method judgement -- exact
   "OPTIONS" only. The Allow list bytes moved to
   src/api/allow_header in api-15 and are pinned
   there (tests/api_allow_header_test.c). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/options_method.h"

int main(void) {
  assert(tc_api_is_options("OPTIONS") == 1);
  /* Case-sensitive, exact-length: near misses are
     other methods and keep their 405/404. */
  assert(tc_api_is_options("options") == 0);
  assert(tc_api_is_options("Options") == 0);
  assert(tc_api_is_options("OPTIONS ") == 0);
  assert(tc_api_is_options(" OPTIONS") == 0);
  assert(tc_api_is_options("OPTIONSX") == 0);
  assert(tc_api_is_options("OPTION") == 0);
  assert(tc_api_is_options("") == 0);
  assert(tc_api_is_options(NULL) == 0);

  puts("api-options-method-ok");
  return 0;
}
