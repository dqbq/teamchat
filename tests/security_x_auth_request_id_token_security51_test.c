/* security-51 unit guard: valid
   X-Auth-Request-Id-Token claim
   (live shape in
   tests/security51_x_auth_request_id_token.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_auth_request_id_token_security51.h"
static int bad(const char *req) {
  return tc_security51_x_auth_request_id_token_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: Bearer eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: abcdefghij0123456789\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: aaaaaaaa.bbbbbbbb.cccccccc.dddddddd\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9..sig-_part123456\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: .eyJzdWIiOiIxIn0.sig-_part1234567\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig+/part123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig,part12345\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig;part12345\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig:part12345\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Tokens: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token-Extra: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-auth-request-id-token:\t eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxMjM0NTY3ODkwIn0.signature-_part123 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJIUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123==\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Id-Token: junk junk\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Auth-Request-Id-Token: eyJhbGciOiJSUzI1NiJ9.eyJzdWIiOiIxIn0.sig-_part123\r\n") == 0);
  assert(tc_security51_x_auth_request_id_token_bad(NULL, 3) == 1);
  assert(tc_security51_x_auth_request_id_token_bad(NULL, 0) == 0);
  assert(tc_security51_x_auth_request_id_token_bad("", 0) == 0);
  printf("security-x-auth-request-id-token-ok\n");
  return 0;
}
