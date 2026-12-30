/* api-27 unit guard: declared
   Content-Digest judged against the
   digest-free origin (live shape in
   tests/api27_content_digest.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/content_digest_api27.h"

static int bad(const char *req) {
  return tc_api_content_digest_bad_api27(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty field declares no digest: bare,
     OWS-only, and duplicate empties. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Content-Digest:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Content-Digest:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Content-Digest:\r\n"
             "Content-Digest: \r\n\r\n") == 0);
  /* Lookalike fields are inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Content-Digest-X: sha-256=:AA==:\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Content-Digest: sha-256=:AA==:\r\n"
             "\r\n") == 0);
  /* Any non-empty value is bad: a named
     algorithm, any field case, OWS around
     the value, a malformed value, and a
     duplicate pair where one is non-empty. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Content-Digest: sha-256=:AA==:\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "content-digest:\t sha-512=:BB==: \r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Content-Digest: garbage\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Content-Digest:\r\n"
             "Content-Digest: sha-256=:AA==:\r\n"
             "\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Content-Digest: sha-256=:AA==:\r\n")
         == 0);
  /* NULL/empty contract. */
  assert(tc_api_content_digest_bad_api27(
             NULL, 3) == 1);
  assert(tc_api_content_digest_bad_api27(
             NULL, 0) == 0);
  assert(tc_api_content_digest_bad_api27(
             "", 0) == 0);
  printf("api-content-digest-ok\n");
  return 0;
}
