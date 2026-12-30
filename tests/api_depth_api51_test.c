/* api-51 unit guard: declared
   Depth (live shape in
   tests/api51_depth.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/depth_api51.h"
static int bad(const char *req) {
  return tc_api_depth_bad_api51(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: 2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: 01\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: 1,noroot\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: \"1\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: infinity junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: 0, 1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth2: 1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Depth: infinity\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <http:abc>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDepth: 0\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\ndepth:\t 1 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nDepth: infinity\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nDepth: INFINITY\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nDepth: nope\r\nDepth: 1\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nDepth: infinity\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nDepth: 1\r\n") == 0);
  assert(tc_api_depth_bad_api51(NULL, 3) == 1);
  assert(tc_api_depth_bad_api51(NULL, 0) == 0);
  assert(tc_api_depth_bad_api51("", 0) == 0);
  printf("api-depth-ok\n");
  return 0;
}
