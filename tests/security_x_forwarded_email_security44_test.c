/* security-44 unit guard: valid
   X-Forwarded-Email claim (live shape
   in tests/security44_x_forwarded_email.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_forwarded_email_security44.h"
static int bad(const char *req) {
  return tc_security44_x_forwarded_email_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: not-an-email\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: a@b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: a@@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: .a@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: a..b@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: a@-example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: a@example.c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: a b@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Emails: a@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Forwarded-Email: a@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: owner@example.com\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-forwarded-email:\t first.last+tag@sub.example.co.uk \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Email: junk\r\nX-Forwarded-Email: a@example.com\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Forwarded-Email: a@example.com\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Forwarded-Email: a@example.com\r\n") == 0);
  assert(tc_security44_x_forwarded_email_bad(NULL, 3) == 1);
  assert(tc_security44_x_forwarded_email_bad(NULL, 0) == 0);
  assert(tc_security44_x_forwarded_email_bad("", 0) == 0);
  printf("security-x-forwarded-email-ok\n");
  return 0;
}
