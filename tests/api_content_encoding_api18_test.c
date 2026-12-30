/* api-18: declared Content-Encoding judgement for
   the form POST. Absent or a single "identity" is
   the only shape the handler's raw form parse can
   truthfully serve; every other coding, list,
   empty or duplicate value is refused (415 at the
   entry point, guarded live by
   tests/api18_content_encoding.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/content_encoding_api18.h"

static void ok(const char *req) {
  assert(tc_api_content_encoding_bad_api18(
             req, strlen(req)) == 0);
}
static void bad(const char *req) {
  assert(tc_api_content_encoding_bad_api18(
             req, strlen(req)) == 1);
}
int main(void) {
  /* Absent: every current sender. */
  ok("POST /api/post HTTP/1.1\r\nHost: x\r\n"
     "Content-Length: 0\r\n\r\n");
  /* The one legal coding, case/OWS variants. */
  ok("POST /api/post HTTP/1.1\r\nHost: x\r\n"
     "Content-Encoding: identity\r\n\r\n");
  ok("POST /api/post HTTP/1.1\r\nHost: x\r\n"
     "content-encoding:IDENTITY \t\r\n\r\n");
  ok("POST /api/post HTTP/1.0\nHost: x\n"
     "Content-Encoding:\tIdentity\n\n");
  /* Real codings this server cannot decode. */
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: gzip\r\n\r\n");
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: deflate\r\n\r\n");
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: br\r\n\r\n");
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: x-custom\r\n\r\n");
  /* A list names codings applied in order: even
     one ending in identity was coded first. */
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: gzip, identity\r\n\r\n");
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: identity, identity\r\n\r\n");
  /* Empty, parameterised and junk-suffixed values
     are off-grammar, never prefix-matched. */
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding:\r\n\r\n");
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: identity;q=1\r\n\r\n");
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: identityx\r\n\r\n");
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: identit\r\n\r\n");
  /* Duplicate field, even identical identity. */
  bad("POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Encoding: identity\r\n"
      "Content-Encoding: identity\r\n\r\n");
  /* Lookalike names and the token inside another
     field's value are inert; a declaration inside
     the body is never scanned. */
  ok("POST /api/post HTTP/1.1\r\nHost: x\r\n"
     "X-Content-Encoding: gzip\r\n\r\n");
  ok("POST /api/post HTTP/1.1\r\nHost: x\r\n"
     "X-Note: Content-Encoding: gzip\r\n\r\n");
  ok("POST /api/post HTTP/1.1\r\nHost: x\r\n"
     "Content-Length: 24\r\n\r\n"
     "Content-Encoding: gzip\r\n");
  /* NULL/empty contract from the header. */
  assert(tc_api_content_encoding_bad_api18(NULL, 0)
         == 0);
  assert(tc_api_content_encoding_bad_api18(NULL, 3)
         == 1);
  assert(tc_api_content_encoding_bad_api18("", 0)
         == 0);
  printf("api-content-encoding-api18-ok\n");
  return 0;
}
