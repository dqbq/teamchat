/* api-40 unit guard: declared
   Signature-Input judged against
   the no-signature-verification
   origin (live shape in
   tests/api40_signature_input.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/signature_input_api40.h"

static int bad(const char *req) {
  return tc_api_signature_input_bad_api40(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty and OWS-only declare no signature
     parameters. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature-Input:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature-Input: \t \r\n\r\n") == 0);
  /* Lookalike fields are inert, including
     Signature-Input2, X-Signature-Input and
     the bare Signature companion. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature-Input2: sig1=()\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Signature-Input: sig1=()\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature: sig1=:abc:\r\n\r\n") == 0);
  /* A declared value is bad: any field-name
     case, OWS around it, a duplicate field
     carrying it after an empty one, a bare
     word, and on POST too. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature-Input: sig1=(\"@method\")"
             ";keyid=\"k\"\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "signature-input:\t sig1=() \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature-Input:\r\n"
             "Signature-Input: sig1=()\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Signature-Input: nope\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Signature-Input: sig1=()\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Signature-Input: sig1=()\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_signature_input_bad_api40(
             NULL, 3) == 1);
  assert(tc_api_signature_input_bad_api40(
             NULL, 0) == 0);
  assert(tc_api_signature_input_bad_api40(
             "", 0) == 0);
  printf("api-signature-input-ok\n");
  return 0;
}
