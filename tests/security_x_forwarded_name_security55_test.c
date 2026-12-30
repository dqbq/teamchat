/* security-55 unit guard: valid
   X-Forwarded-Name claim (live shape
   in tests/security55_x_forwarded_name.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_forwarded_name_security55.h"
static int bad(const char *req) {
  return tc_security55_x_forwarded_name_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name:   \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: John123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: john@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: john_doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: John  Doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: -John Doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: John Doe-\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Names: John Doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Forwarded-Name: John Doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: John Doe\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-forwarded-name:\t Mary-Jane O'Brien Jr. \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: J. R. Tolkien\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Name: junk123\r\nX-Forwarded-Name: John Doe\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Forwarded-Name: John Doe\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Forwarded-Name: John Doe\r\n") == 0);
  assert(tc_security55_x_forwarded_name_bad(NULL, 3) == 1);
  assert(tc_security55_x_forwarded_name_bad(NULL, 0) == 0);
  assert(tc_security55_x_forwarded_name_bad("", 0) == 0);
  printf("security-x-forwarded-name-ok\n");
  return 0;
}
