/* api-33 unit guard: declared
   Want-Content-Digest judged against
   the digest-less origin (live shape
   in tests/api33_want_content_digest.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/want_content_digest_api33.h"

static int bad(const char *req) {
  return tc_api_want_content_digest_bad_api33(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty, all-zero (explicitly no digest
     wanted), and not one valid preference
     dictionary: a bare algorithm, an
     upper-case key, a negative, over-10,
     decimal or quoted preference, a
     parameter, an inner space, an empty
     member, a trailing comma, and one
     bad member among good ones. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=0\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: "
             "sha-256=0, unixsum=0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: SHA-256=10\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=-1\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=11\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=1.0\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=\"10\"\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=10;x=1\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256 =10\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: "
             "sha-256=10,,sha-512=3\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=10,\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: "
             "sha-256=10, bad member\r\n\r\n") == 0);
  /* Lookalike fields are inert, including
     Want-Repr-Digest and Content-Digest. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Repr-Digest: sha-256=10\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Want-Content-Digest: sha-256=10\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digests: sha-256=10\r\n"
             "\r\n") == 0);
  /* One valid dictionary with a positive
     preference is bad: the top preference,
     the lowest positive, several
     algorithms, any field-name case, OWS
     around members, a positive beside a
     zero, a duplicate field carrying the
     positive (a later 0 does not cancel
     it), and on POST as well as GET. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=10\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-512=1\r\n"
             "\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "want-content-digest:\t sha-256=10 , "
             "sha-512=3 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: "
             "unixsum=0, sha-256=5\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=0\r\n"
             "Want-Content-Digest: sha-256=10\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=10\r\n"
             "Want-Content-Digest: sha-256=0\r\n"
             "\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Want-Content-Digest: sha-256=10\r\n"
             "\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Want-Content-Digest: sha-256=10\r\n")
         == 0);
  /* NULL/empty contract. */
  assert(tc_api_want_content_digest_bad_api33(
             NULL, 3) == 1);
  assert(tc_api_want_content_digest_bad_api33(
             NULL, 0) == 0);
  assert(tc_api_want_content_digest_bad_api33(
             "", 0) == 0);
  printf("api-want-content-digest-ok\n");
  return 0;
}
