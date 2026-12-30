/* security-46 unit guard: valid
   X-Auth-Request-User claim (live shape
   in tests/security46_x_auth_request_user.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_auth_request_user_security46.h"
static int bad(const char *req) {
  return tc_security46_x_auth_request_user_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: owner root\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: owner,root\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: owner;root\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: \"owner\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: dom/owner\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: -owner\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: owner.\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: a..b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: a@b@c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: a.@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Users: owner\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User-Extra: owner\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Auth-Request-User: owner\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: owner\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-auth-request-user:\t first.last+tag@sub.example.co.uk \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-User: junk junk\r\nX-Auth-Request-User: owner\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Auth-Request-User: you\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Auth-Request-User: owner\r\n") == 0);
  assert(tc_security46_x_auth_request_user_bad(NULL, 3) == 1);
  assert(tc_security46_x_auth_request_user_bad(NULL, 0) == 0);
  assert(tc_security46_x_auth_request_user_bad("", 0) == 0);
  printf("security-x-auth-request-user-ok\n");
  return 0;
}
