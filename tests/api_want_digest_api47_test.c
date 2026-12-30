/* api-47 unit guard: declared
   Want-Digest (live shape in
   tests/api47_want_digest.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/want_digest_api47.h"
static int bad(const char *req) {
  return tc_api_want_digest_bad_api47(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256;q=0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256;q=0.000, md5;q=0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha 256\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256,\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: ,sha-256\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256;;q=1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256;q=2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256;q=1.001\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256;q=0.1234\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256;q=.5\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256;x=1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: \"sha-256\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest2: sha-256\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Want-Digest: sha-256\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Content-Digest: sha-256=10\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDigest: sha-256=abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nwant-digest:\t SHA-256;q=0.5 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: md5;q=0, sha-512;q=1.000\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256 ; q = 0.001\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: nope;q=0\r\nWant-Digest: md5\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nWant-Digest: sha-256\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nWant-Digest: sha-256\r\n") == 0);
  assert(tc_api_want_digest_bad_api47(NULL, 3) == 1);
  assert(tc_api_want_digest_bad_api47(NULL, 0) == 0);
  assert(tc_api_want_digest_bad_api47("", 0) == 0);
  printf("api-want-digest-ok\n");
  return 0;
}
