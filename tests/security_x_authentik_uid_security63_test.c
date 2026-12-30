/* security-63 unit guard: valid
   X-Authentik-Uid claim
   (live shape in
   tests/security63_x_authentik_uid.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_authentik_uid_security63.h"
static int bad(const char *req) {
  return tc_security63_x_authentik_uid_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: user 42\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: 42,43\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: 42;43\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: alice@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: \"42\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: -42\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: 42-\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: 4..2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uids: 42\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid-Extra: 42\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Authentik-Uid: 42\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: 42\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-authentik-uid:\t 9f2c1a4e-7b3d-4e5f-8a6b-1c2d3e4f5a6b \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: acct_42.1\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: a\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Uid: junk junk\r\nX-Authentik-Uid: 42\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Authentik-Uid: 42\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Authentik-Uid: 42\r\n") == 0);
  assert(tc_security63_x_authentik_uid_bad(NULL, 3) == 1);
  assert(tc_security63_x_authentik_uid_bad(NULL, 0) == 0);
  assert(tc_security63_x_authentik_uid_bad("", 0) == 0);
  printf("security-x-authentik-uid-ok\n");
  return 0;
}
