/* security-60 unit guard: valid
   X-Authentik-Username claim
   (live shape in
   tests/security60_x_authentik_username.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_authentik_username_security60.h"
static int bad(const char *req) {
  return tc_security60_x_authentik_username_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: two words\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: alice,bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: alice;bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: \"alice\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: a/b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: auth0|abc123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: urn:example:123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: -alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: alice-\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: a..b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: a@b@c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: @example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Usernames: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username-Extra: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Authentik-Username: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-authentik-username:\t 12345678901234567890 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: alice.smith\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: alice@example.com\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Username: junk junk\r\nX-Authentik-Username: bob+tag\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Authentik-Username: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Authentik-Username: 550e8400-e29b-41d4-a716-446655440000\r\n") == 0);
  assert(tc_security60_x_authentik_username_bad(NULL, 3) == 1);
  assert(tc_security60_x_authentik_username_bad(NULL, 0) == 0);
  assert(tc_security60_x_authentik_username_bad("", 0) == 0);
  printf("security-x-authentik-username-ok\n");
  return 0;
}
