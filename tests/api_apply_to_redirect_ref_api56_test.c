/* api-56 unit guard: declared
   Apply-To-Redirect-Ref (live
   shape in tests/api56_apply_
   to_redirect_ref.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/apply_to_redirect_ref_api56.h"
static int bad(const char *req) {
  return tc_api_apply_to_redirect_ref_bad_api56(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: true\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: yes\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: 1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: TT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: \"T\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: T junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref2: T\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Apply-To-Redirect-Ref: T\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: http://x/y\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: T\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\napply-to-redirect-ref:\t F \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: t\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nApply-To-Redirect-Ref: junk\r\nApply-To-Redirect-Ref: F\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nApply-To-Redirect-Ref: T\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nApply-To-Redirect-Ref: T\r\n") == 0);
  assert(tc_api_apply_to_redirect_ref_bad_api56(NULL, 3) == 1);
  assert(tc_api_apply_to_redirect_ref_bad_api56(NULL, 0) == 0);
  assert(tc_api_apply_to_redirect_ref_bad_api56("", 0) == 0);
  printf("api-apply-to-redirect-ref-ok\n");
  return 0;
}
