/* api-54 unit guard: declared
   Overwrite (live shape in
   tests/api54_overwrite.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/overwrite_api54.h"
static int bad(const char *req) {
  return tc_api_overwrite_bad_api54(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: true\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: yes\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: 1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: TT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: \"T\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: T, F\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite2: T\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Overwrite: F\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf: junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: T\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\noverwrite:\t f \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: F\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: t\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: nope\r\nOverwrite: T\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nOverwrite: F\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nOverwrite: T\r\n") == 0);
  assert(tc_api_overwrite_bad_api54(NULL, 3) == 1);
  assert(tc_api_overwrite_bad_api54(NULL, 0) == 0);
  assert(tc_api_overwrite_bad_api54("", 0) == 0);
  printf("api-overwrite-ok\n");
  return 0;
}
