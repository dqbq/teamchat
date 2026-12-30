/* api-64 unit guard: declared
   Originator (live shape in tests/
   api64_originator.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/originator_api64.h"
static int bad(const char *req) {
  return tc_api_originator_bad_api64(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: a@b.example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: mailto:a@b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: mailto:@b.example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: mailto:a@.example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: <mailto:a@b.example>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: \"mailto:a@b.example\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: mailto:a@b.example, mailto:c@d.example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: mailto:a@b.example junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginators: mailto:a@b.example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Originator: mailto:a@b.example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrigin: mailto:a@b.example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOriginator: mailto:a@b.example\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\noriginator:\t MAILTO:First.Last+tag@sub.b-example.com \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nOriginator: junk\r\nOriginator: mailto:a@b.example\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nOriginator: mailto:a@b.example\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nOriginator: mailto:a@b.example\r\n") == 0);
  assert(tc_api_originator_bad_api64(NULL, 3) == 1);
  assert(tc_api_originator_bad_api64(NULL, 0) == 0);
  assert(tc_api_originator_bad_api64("", 0) == 0);
  printf("api-originator-ok\n");
  return 0;
}
