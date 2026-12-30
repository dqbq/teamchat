/* security-52 unit guard: valid
   X-Forwarded-Preferred-Username claim
   (live shape in
   tests/security52_x_forwarded_preferred_username.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_forwarded_preferred_username_security52.h"
static int bad(const char *req) {
  return tc_security52_x_forwarded_preferred_username_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: alice bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: alice,bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: alice;bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: -alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: alice.\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: a..b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: a@b@c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-User: alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username-Extra: alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Forwarded-Preferred-Username: alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: alice\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-forwarded-preferred-username:\t alice.smith-1_ops+tag \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: alice@example.com\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Preferred-Username: junk junk\r\nX-Forwarded-Preferred-Username: alice\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Forwarded-Preferred-Username: alice\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Forwarded-Preferred-Username: alice\r\n") == 0);
  assert(tc_security52_x_forwarded_preferred_username_bad(NULL, 3) == 1);
  assert(tc_security52_x_forwarded_preferred_username_bad(NULL, 0) == 0);
  assert(tc_security52_x_forwarded_preferred_username_bad("", 0) == 0);
  printf("security-x-forwarded-preferred-username-ok\n");
  return 0;
}
