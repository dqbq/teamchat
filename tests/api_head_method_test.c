/* api-13: HEAD method judgement -- exact "HEAD" only,
   dispatch maps HEAD to GET and nothing else moves. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/head_method.h"

int main(void) {
  assert(tc_api_is_head("HEAD") == 1);
  /* Case-sensitive, exact-length: near misses are
     other methods and keep their 405/404. */
  assert(tc_api_is_head("head") == 0);
  assert(tc_api_is_head("Head") == 0);
  assert(tc_api_is_head("HEAD ") == 0);
  assert(tc_api_is_head(" HEAD") == 0);
  assert(tc_api_is_head("HEADX") == 0);
  assert(tc_api_is_head("HEA") == 0);
  assert(tc_api_is_head("") == 0);
  assert(tc_api_is_head(NULL) == 0);

  assert(strcmp(tc_api_dispatch_method("HEAD"),
                "GET") == 0);
  /* Every other method dispatches as itself, so
     POST-only routes still 405 a HEAD and unknown
     methods still 404/405 exactly as before. */
  assert(strcmp(tc_api_dispatch_method("GET"),
                "GET") == 0);
  assert(strcmp(tc_api_dispatch_method("POST"),
                "POST") == 0);
  assert(strcmp(tc_api_dispatch_method("head"),
                "head") == 0);
  assert(strcmp(tc_api_dispatch_method("DELETE"),
                "DELETE") == 0);
  assert(strcmp(tc_api_dispatch_method(""), "") == 0);
  assert(strcmp(tc_api_dispatch_method(NULL), "") == 0);

  puts("api-head-method-ok");
  return 0;
}
