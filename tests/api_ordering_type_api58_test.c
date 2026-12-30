/* api-58 unit guard: declared
   Ordering-Type (live shape in
   tests/api58_ordering_type.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/ordering_type_api58.h"
static int bad(const char *req) {
  return tc_api_ordering_type_bad_api58(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: custom\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: /orderings/x\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: DAV:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: 1DAV:custom\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: DAV:custom junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: DAV:custom#frag\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: DAV:%zz\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: DAV:a%2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: DAV:<x>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Types: DAV:custom\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Ordering-Type: DAV:custom\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nPosition: first\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: DAV:custom\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nordering-type:\t DAV:unordered \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: http://example.org/orderings/compass.html\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: urn:example:order%20x\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: junk\r\nOrdering-Type: DAV:custom\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nOrdering-Type: DAV:custom\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nOrdering-Type: DAV:custom\r\n") == 0);
  assert(tc_api_ordering_type_bad_api58(NULL, 3) == 1);
  assert(tc_api_ordering_type_bad_api58(NULL, 0) == 0);
  assert(tc_api_ordering_type_bad_api58("", 0) == 0);
  printf("api-ordering-type-ok\n");
  return 0;
}
