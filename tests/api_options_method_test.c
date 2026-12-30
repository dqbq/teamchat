/* api-14: OPTIONS method judgement -- exact
   "OPTIONS" only, Allow list per primary method,
   everything else fails closed. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/options_method.h"

int main(void) {
  char out[64];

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

  /* GET routes also serve HEAD and OPTIONS; the
     POST route serves only itself and OPTIONS. */
  assert(tc_api_options_allow_header(
             "GET", out, sizeof out) == 1);
  assert(strcmp(out,
                "Allow: GET, HEAD, OPTIONS\r\n") == 0);
  assert(tc_api_options_allow_header(
             "POST", out, sizeof out) == 1);
  assert(strcmp(out,
                "Allow: POST, OPTIONS\r\n") == 0);

  /* Any other primary method fails closed, empty:
     no caller value can inject a header line. */
  assert(tc_api_options_allow_header(
             "DELETE", out, sizeof out) == 0);
  assert(out[0] == 0);
  assert(tc_api_options_allow_header(
             "GET\r\nX-Evil: 1", out, sizeof out) == 0);
  assert(out[0] == 0);
  assert(tc_api_options_allow_header(
             "", out, sizeof out) == 0);
  assert(out[0] == 0);
  assert(tc_api_options_allow_header(
             NULL, out, sizeof out) == 0);
  assert(out[0] == 0);

  /* Too small a buffer never emits a truncated
     Allow; exact fit (line + NUL) succeeds. */
  assert(tc_api_options_allow_header("GET", out, 27) == 0);
  assert(out[0] == 0);
  assert(tc_api_options_allow_header("GET", out, 28) == 1);
  assert(strcmp(out,
                "Allow: GET, HEAD, OPTIONS\r\n") == 0);
  assert(tc_api_options_allow_header("POST", out, 22) == 0);
  assert(tc_api_options_allow_header("POST", out, 23) == 1);
  assert(tc_api_options_allow_header("GET", NULL, 64) == 0);
  assert(tc_api_options_allow_header("GET", out, 0) == 0);

  puts("api-options-method-ok");
  return 0;
}
