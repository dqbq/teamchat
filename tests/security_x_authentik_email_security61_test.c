/* security-61 unit guard: valid
   X-Authentik-Email claim
   (live shape in
   tests/security61_x_authentik_email.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_authentik_email_security61.h"
static int bad(const char *req) {
  return tc_security61_x_authentik_email_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@example.c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@example.123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: .alice@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice.@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: al..ice@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@-example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@example-.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: Alice <alice@example.com>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: \"alice\"@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@example.com,bob@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@[127.0.0.1]\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Emails: alice@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email-Extra: alice@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Authentik-Email: alice@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: alice@example.com\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-authentik-email:\t alice.smith+tag@mail.example.co.uk \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: a@b.co\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Email: junk\r\nX-Authentik-Email: bob@example.org\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Authentik-Email: alice@example.com\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Authentik-Email: alice@example.com\r\n") == 0);
  assert(tc_security61_x_authentik_email_bad(NULL, 3) == 1);
  assert(tc_security61_x_authentik_email_bad(NULL, 0) == 0);
  assert(tc_security61_x_authentik_email_bad("", 0) == 0);
  printf("security-x-authentik-email-ok\n");
  return 0;
}
