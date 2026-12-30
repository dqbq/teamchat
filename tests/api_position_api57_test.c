/* api-57 unit guard: declared
   Position (live shape in
   tests/api57_position.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/position_api57.h"
static int bad(const char *req) {
  return tc_api_position_bad_api57(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: middle\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: first junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: firstly\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: before\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: after \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: beforehand x\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: before a/b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: before a b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: before %zz\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: before a%2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: before ;x\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: before a?b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition2: first\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Position: first\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Types: DAV:custom\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: first\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nposition:\t LAST \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nPosition: after requirements.html\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nPosition: Before a%20b;v=1\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nPosition: junk\r\nPosition: last\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nPosition: first\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nPosition: first\r\n") == 0);
  assert(tc_api_position_bad_api57(NULL, 3) == 1);
  assert(tc_api_position_bad_api57(NULL, 0) == 0);
  assert(tc_api_position_bad_api57("", 0) == 0);
  printf("api-position-ok\n");
  return 0;
}
