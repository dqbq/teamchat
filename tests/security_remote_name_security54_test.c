/* security-54 unit guard: valid
   Remote-Name claim (live shape
   in tests/security54_remote_name.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/remote_name_security54.h"
static int bad(const char *req) {
  return tc_security54_remote_name_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name:   \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: John123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: john@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: john_doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: John  Doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: -John Doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: John Doe-\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Names: John Doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Remote-Name: John Doe\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: John Doe\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nremote-name:\t Mary-Jane O'Brien Jr. \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: J. R. Tolkien\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nRemote-Name: junk123\r\nRemote-Name: John Doe\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nRemote-Name: John Doe\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nRemote-Name: John Doe\r\n") == 0);
  assert(tc_security54_remote_name_bad(NULL, 3) == 1);
  assert(tc_security54_remote_name_bad(NULL, 0) == 0);
  assert(tc_security54_remote_name_bad("", 0) == 0);
  printf("security-remote-name-ok\n");
  return 0;
}
