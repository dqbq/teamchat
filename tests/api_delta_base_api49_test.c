/* api-49 unit guard: declared
   Delta-Base (live shape in
   tests/api49_delta_base.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/delta_base_api49.h"
static int bad(const char *req) {
  return tc_api_delta_base_bad_api49(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: \"abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: \"a b\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: W/abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: w/\"abc\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: \"abc\" junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: \"abc\", \"def\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base2: \"abc\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Delta-Base: \"abc\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: \"abc\"\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\ndelta-base:\t \"abc123\" \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: W/\"abc\"\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: \"\"\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: nope\r\nDelta-Base: \"abc\"\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nDelta-Base: \"abc\"\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nDelta-Base: \"abc\"\r\n") == 0);
  assert(tc_api_delta_base_bad_api49(NULL, 3) == 1);
  assert(tc_api_delta_base_bad_api49(NULL, 0) == 0);
  assert(tc_api_delta_base_bad_api49("", 0) == 0);
  printf("api-delta-base-ok\n");
  return 0;
}
