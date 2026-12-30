/* api-42 unit guard: declared
   Signature judged against the
   no-signature-verification
   origin (live shape in
   tests/api42_signature.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/signature_api42.h"

static int bad(const char *req) {
  return tc_api_signature_bad_api42(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty and OWS-only carry no signature
     bytes. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature: \t \r\n\r\n") == 0);
  /* Lookalike fields are inert here,
     including Signature2, X-Signature and
     the Signature-Input companion (api-40
     refuses that one in the server). */
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature2: sig1=:abc:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Signature: sig1=:abc:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature-Input: sig1=()\r\n\r\n") == 0);
  /* A declared value is bad: any field-name
     case, OWS around it, a duplicate field
     carrying it after an empty one, a bare
     word, and on POST too. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature: sig1=:aGVsbG8=:\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "signature:\t sig1=:abc: \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature:\r\n"
             "Signature: sig1=:abc:\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature: nope\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Signature: sig1=:abc:\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Signature: sig1=:abc:\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_signature_bad_api42(
             NULL, 3) == 1);
  assert(tc_api_signature_bad_api42(
             NULL, 0) == 0);
  assert(tc_api_signature_bad_api42(
             "", 0) == 0);
  printf("api-signature-ok\n");
  return 0;
}
