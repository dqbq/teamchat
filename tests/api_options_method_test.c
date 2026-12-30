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

  /* api-16: asterisk-form is exact on both halves. */
  assert(tc_api_is_options_asterisk("OPTIONS", "*") == 1);
  assert(tc_api_is_options_asterisk("options", "*") == 0);
  assert(tc_api_is_options_asterisk("OPTIONSX", "*") == 0);
  assert(tc_api_is_options_asterisk("GET", "*") == 0);
  assert(tc_api_is_options_asterisk("HEAD", "*") == 0);
  assert(tc_api_is_options_asterisk("POST", "*") == 0);
  assert(tc_api_is_options_asterisk("OPTIONS", "**") == 0);
  assert(tc_api_is_options_asterisk("OPTIONS", "*?x") == 0);
  assert(tc_api_is_options_asterisk("OPTIONS", "/*") == 0);
  assert(tc_api_is_options_asterisk("OPTIONS", "* ") == 0);
  assert(tc_api_is_options_asterisk("OPTIONS", " *") == 0);
  assert(tc_api_is_options_asterisk("OPTIONS", "") == 0);
  assert(tc_api_is_options_asterisk("OPTIONS", NULL) == 0);
  assert(tc_api_is_options_asterisk(NULL, "*") == 0);
  assert(tc_api_is_options_asterisk(NULL, NULL) == 0);

  puts("api-options-method-ok");
  return 0;
}
