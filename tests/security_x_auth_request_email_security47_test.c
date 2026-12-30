/* security-47 unit guard: valid
   X-Auth-Request-Email claim (live shape
   in tests/security47_x_auth_request_email.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_auth_request_email_security47.h"
static int bad(const char *req) {
  return tc_security47_x_auth_request_email_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: owner\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: owner@example\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: owner root@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: a@example.com,b@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: a@example.com;b@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: \"owner\"@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: Owner <owner@example.com>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: owner@[127.0.0.1]\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: .owner@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: a..b@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: a@b@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: owner@-example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: owner@example.c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Emails: owner@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email-Extra: owner@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Auth-Request-Email: owner@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: owner@example.com\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-auth-request-email:\t first.last+tag@sub.example.co.uk \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Email: junk junk\r\nX-Auth-Request-Email: owner@example.com\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Auth-Request-Email: you@example.com\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Auth-Request-Email: owner@example.com\r\n") == 0);
  assert(tc_security47_x_auth_request_email_bad(NULL, 3) == 1);
  assert(tc_security47_x_auth_request_email_bad(NULL, 0) == 0);
  assert(tc_security47_x_auth_request_email_bad("", 0) == 0);
  printf("security-x-auth-request-email-ok\n");
  return 0;
}
