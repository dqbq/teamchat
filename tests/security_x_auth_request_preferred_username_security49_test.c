/* security-49 unit guard: valid
   X-Auth-Request-Preferred-Username claim
   (live shape in
   tests/security49_x_auth_request_preferred_username.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_auth_request_preferred_username_security49.h"
static int bad(const char *req) {
  return tc_security49_x_auth_request_preferred_username_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: alice bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: alice,bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: alice;bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: -alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: alice.\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: a..b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: a@b@c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-User: alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username-Extra: alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Auth-Request-Preferred-Username: alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: alice\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-auth-request-preferred-username:\t alice.smith-1_ops+tag \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: alice@example.com\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Preferred-Username: junk junk\r\nX-Auth-Request-Preferred-Username: alice\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Auth-Request-Preferred-Username: alice\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Auth-Request-Preferred-Username: alice\r\n") == 0);
  assert(tc_security49_x_auth_request_preferred_username_bad(NULL, 3) == 1);
  assert(tc_security49_x_auth_request_preferred_username_bad(NULL, 0) == 0);
  assert(tc_security49_x_auth_request_preferred_username_bad("", 0) == 0);
  printf("security-x-auth-request-preferred-username-ok\n");
  return 0;
}
