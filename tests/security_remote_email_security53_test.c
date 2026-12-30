/* security-53 unit guard: valid
   Remote-Email claim (live shape
   in tests/security53_remote_email.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/remote_email_security53.h"
static int bad(const char *req) {
  return tc_security53_remote_email_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: not-an-email\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: a@b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: a@@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: .a@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: a..b@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: a@-example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: a@example.c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: a b@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Emails: a@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Remote-Email: a@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: owner@example.com\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nremote-email:\t first.last+tag@sub.example.co.uk \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nRemote-Email: junk\r\nRemote-Email: a@example.com\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nRemote-Email: a@example.com\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nRemote-Email: a@example.com\r\n") == 0);
  assert(tc_security53_remote_email_bad(NULL, 3) == 1);
  assert(tc_security53_remote_email_bad(NULL, 0) == 0);
  assert(tc_security53_remote_email_bad("", 0) == 0);
  printf("security-remote-email-ok\n");
  return 0;
}
