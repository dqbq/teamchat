/* api-52 unit guard: declared
   Timeout (live shape in
   tests/api52_timeout.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/timeout_api52.h"
static int bad(const char *req) {
  return tc_api_timeout_bad_api52(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout: Second-\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout: Second-x\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout: Second-60x\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout: Infinity\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout: \"Infinite\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout: Second-600 junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout2: Infinite\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Timeout: Second-600\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: 2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nTimeout: Infinite\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\ntimeout:\t Second-600 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nTimeout: INFINITE\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nTimeout: Second-0\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nTimeout: Infinite, Second-4100000000\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nTimeout: nope, second-5\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nTimeout: nope\r\nTimeout: Second-5\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nTimeout: Second-600\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nTimeout: Infinite\r\n") == 0);
  assert(tc_api_timeout_bad_api52(NULL, 3) == 1);
  assert(tc_api_timeout_bad_api52(NULL, 0) == 0);
  assert(tc_api_timeout_bad_api52("", 0) == 0);
  printf("api-timeout-ok\n");
  return 0;
}
