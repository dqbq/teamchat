/* security-50 unit guard: valid
   X-Auth-Request-Access-Token claim
   (live shape in
   tests/security50_x_auth_request_access_token.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_auth_request_access_token_security50.h"
static int bad(const char *req) {
  return tc_security50_x_auth_request_access_token_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: Bearer abcdefghij\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abcdefgh,ijklmnop\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abcdefgh;ijklmnop\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abcdefgh:ijklmnop\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: -abcdefghij\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abcdefghij.\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abcd..efghij\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abcd=efghij\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Tokens: abcdefghij\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token-Extra: abcdefghij\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Auth-Request-Access-Token: abcdefghij\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abcdefghij\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-auth-request-access-token:\t ya29.AHES6ZRnExample_123-abc \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: abcdEFGH1234+/xyz==\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Access-Token: junk junk\r\nX-Auth-Request-Access-Token: abcdefghij\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Auth-Request-Access-Token: abcdefghij\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Auth-Request-Access-Token: abcdefghij\r\n") == 0);
  assert(tc_security50_x_auth_request_access_token_bad(NULL, 3) == 1);
  assert(tc_security50_x_auth_request_access_token_bad(NULL, 0) == 0);
  assert(tc_security50_x_auth_request_access_token_bad("", 0) == 0);
  printf("security-x-auth-request-access-token-ok\n");
  return 0;
}
