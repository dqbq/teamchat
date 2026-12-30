/* api-50 unit guard: declared
   Lock-Token (live shape in
   tests/api50_lock_token.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/lock_token_api50.h"
static int bad(const char *req) {
  return tc_api_lock_token_bad_api50(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <abc>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <opaquelocktoken:>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <opaquelocktoken:a b>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <1http:abc>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <http:abc> junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <http:a>, <http:b>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token2: <http:abc>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Lock-Token: <http:abc>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDelta-Base: \"abc\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <opaquelocktoken:abc-123>\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nlock-token:\t <http://example.com/lock/1> \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: <urn:uuid:1234-5678>\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nLock-Token: nope\r\nLock-Token: <http:abc>\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nLock-Token: <http:abc>\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nLock-Token: <http:abc>\r\n") == 0);
  assert(tc_api_lock_token_bad_api50(NULL, 3) == 1);
  assert(tc_api_lock_token_bad_api50(NULL, 0) == 0);
  assert(tc_api_lock_token_bad_api50("", 0) == 0);
  printf("api-lock-token-ok\n");
  return 0;
}
