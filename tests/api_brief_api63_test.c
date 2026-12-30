/* api-63 unit guard: declared
   Brief (live shape in tests/
   api63_brief.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/brief_api63.h"
static int bad(const char *req) {
  return tc_api_brief_bad_api63(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief: true\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief: false\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief: 1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief: tt\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief: \"t\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief: t junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrie: t\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Brief: f\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBriefs: t\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nBrief: t\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nbrief:\t f \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nBrief: T\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nBrief: F\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nBrief: junk\r\nBrief: f\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nBrief: t\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nBrief: t\r\n") == 0);
  assert(tc_api_brief_bad_api63(NULL, 3) == 1);
  assert(tc_api_brief_bad_api63(NULL, 0) == 0);
  assert(tc_api_brief_bad_api63("", 0) == 0);
  printf("api-brief-ok\n");
  return 0;
}
