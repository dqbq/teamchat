/* security-59 unit guard: valid
   X-Forwarded-Subject claim
   (live shape in
   tests/security59_x_forwarded_subject.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_forwarded_subject_security59.h"
static int bad(const char *req) {
  return tc_security59_x_forwarded_subject_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: two words\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: alice,bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: alice;bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: \"alice\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: a/b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: -alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: alice-\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: a..b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: a@b@c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: @example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subjects: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject-Extra: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Forwarded-Subject: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-forwarded-subject:\t 12345678901234567890 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: auth0|abc123\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: alice@example.com\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Subject: junk junk\r\nX-Forwarded-Subject: urn:example:123\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Forwarded-Subject: 550e8400-e29b-41d4-a716-446655440000\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Forwarded-Subject: 550e8400-e29b-41d4-a716-446655440000\r\n") == 0);
  assert(tc_security59_x_forwarded_subject_bad(NULL, 3) == 1);
  assert(tc_security59_x_forwarded_subject_bad(NULL, 0) == 0);
  assert(tc_security59_x_forwarded_subject_bad("", 0) == 0);
  printf("security-x-forwarded-subject-ok\n");
  return 0;
}
