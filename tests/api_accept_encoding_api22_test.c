/* api-22 unit guard: declared Accept-Encoding
   judged against identity, the only coding
   sent (live shape in
   tests/api22_accept_encoding.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/accept_encoding_api22.h"

static int bad(const char *req) {
  return tc_api_accept_encoding_bad_api22(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* An empty field means no coding is wanted:
     identity is exactly right. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: , ,\r\n\r\n") == 0);
  /* Other codings only: the uncoded response
     is still sent (RFC 9110 12.5.3). */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: gzip, deflate, br\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: gzip;q=0\r\n\r\n") == 0);
  /* Identity or star at q>0 allows, any field
     or coding case, OWS around the weight. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: identity\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "accept-encoding:\t IDENTITY ; q=0.5 \r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: *\r\n\r\n") == 0);
  /* A specific identity entry wins over a
     star exclusion, in either order and
     across duplicate fields combined. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: *;q=0, identity\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: identity;q=0.001\r\n"
             "Accept-Encoding: *;q=0\r\n\r\n") == 0);
  /* Identity excluded is bad: directly, by a
     bare star exclusion, and when a star
     allows but the specific entry excludes. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: identity;q=0\r\n"
             "\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Accept-Encoding: gzip, *;q=0.000\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: *, identity;q=0\r\n"
             "\r\n") == 1);
  /* Malformed shapes are bad: out-of-grammar
     q, duplicate q, a non-q parameter, a
     parameter with no coding, junk in the
     coding token, a dangling separator. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: identity;q=2\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: identity;q=0.1234\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: identity;q=1;q=0\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: gzip;level=1\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: ;q=0\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: gzip br\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding: identity;\r\n\r\n") == 1);
  /* Lookalike field and body text are inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Encoding-X: identity;q=0\r\n"
             "\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Accept-Encoding: identity;q=0\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_accept_encoding_bad_api22(
             NULL, 3) == 1);
  assert(tc_api_accept_encoding_bad_api22(
             NULL, 0) == 0);
  assert(tc_api_accept_encoding_bad_api22(
             "", 0) == 0);
  printf("api-accept-encoding-ok\n");
  return 0;
}
