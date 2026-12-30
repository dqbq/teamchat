/* api-44 unit guard: declared
   Want-Repr-Digest (live shape in
   tests/api44_want_repr_digest.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/want_repr_digest_api44.h"
static int bad(const char *req) {
  return tc_api_want_repr_digest_bad_api44(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest: sha-256=0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest: sha-256=0, sha-512=0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest: garbage\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest: SHA-256=10\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest: sha-256=11\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest2: sha-256=10\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Want-Repr-Digest: sha-256=10\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRepr-Digest: sha-256=:abc:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest: sha-256=10\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nwant-repr-digest:\t sha-256=1, sha-512=0 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest: sha-256=0\r\nWant-Repr-Digest: sha-256=5\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nWant-Repr-Digest: sha-256=10\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nWant-Repr-Digest: sha-256=10\r\n") == 0);
  assert(tc_api_want_repr_digest_bad_api44(NULL, 3) == 1);
  assert(tc_api_want_repr_digest_bad_api44(NULL, 0) == 0);
  assert(tc_api_want_repr_digest_bad_api44("", 0) == 0);
  printf("api-want-repr-digest-ok\n");
  return 0;
}
