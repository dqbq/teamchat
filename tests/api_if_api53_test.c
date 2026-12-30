/* api-53 unit guard: declared
   If (live shape in
   tests/api53_if.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/if_api53.h"
static int bad(const char *req) {
  return tc_api_if_bad_api53(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: ()\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: (<>)\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: ([])\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: (<urn:x>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: \"(<urn:x>)\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: <urn:x>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf2: (<urn:x>)\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-If: (<urn:x>)\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Match: \"x\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: (<opaquelocktoken:x>)\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nif:\t (Not [\"etag\"]) \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nIF: (<urn:x> [\"y\"])\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nIf: <http://x/y> (<urn:x>)\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nIf: (<urn:x>) (Not <urn:y>)\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nIf: junk\r\nIf: (<urn:x>)\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nIf: (<urn:x>)\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nIf: (<urn:x>)\r\n") == 0);
  assert(tc_api_if_bad_api53(NULL, 3) == 1);
  assert(tc_api_if_bad_api53(NULL, 0) == 0);
  assert(tc_api_if_bad_api53("", 0) == 0);
  printf("api-if-ok\n");
  return 0;
}
