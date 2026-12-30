/* security-64 unit guard: valid
   X-Authentik-Jwt claim
   (live shape in
   tests/security64_x_authentik_jwt.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_authentik_jwt_security64.h"
static int bad(const char *req) {
  return tc_security64_x_authentik_jwt_bad(
      req, strlen(req));
}
#define JWT "eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiIxIn0.c2ln"
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: opaque-token\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: Bearer " JWT "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: aaaa.bbbb\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: aaaa.bbbb.cccc.dddd\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: aaaa..cccc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: a+b/c.d+e/f.g+h/i==\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: \"" JWT "\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwts: " JWT "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt-Extra: " JWT "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Authentik-Jwt: " JWT "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: " JWT "\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-authentik-jwt:\t " JWT " \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: " JWT "==\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Jwt: junk junk\r\nX-Authentik-Jwt: " JWT "\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Authentik-Jwt: " JWT "\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Authentik-Jwt: " JWT "\r\n") == 0);
  assert(tc_security64_x_authentik_jwt_bad(NULL, 3) == 1);
  assert(tc_security64_x_authentik_jwt_bad(NULL, 0) == 0);
  assert(tc_security64_x_authentik_jwt_bad("", 0) == 0);
  printf("security-x-authentik-jwt-ok\n");
  return 0;
}
