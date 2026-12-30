/* api-43 unit guard: declared
   Repr-Digest (live shape in
   tests/api43_repr_digest.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/repr_digest_api43.h"
static int bad(const char *req) {
  return tc_api_repr_digest_bad_api43(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRepr-Digest:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRepr-Digest: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRepr-Digest2: sha-256=:abc:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Repr-Digest: sha-256=:abc:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Repr-Digest: sha-256=1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nRepr-Digest: sha-256=:aGVsbG8=:\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nrepr-digest:\t sha-256=:abc: \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nRepr-Digest:\r\nRepr-Digest: sha-256=:abc:\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nRepr-Digest: nope\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nRepr-Digest: sha-256=:abc:\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nRepr-Digest: sha-256=:abc:\r\n") == 0);
  assert(tc_api_repr_digest_bad_api43(NULL, 3) == 1);
  assert(tc_api_repr_digest_bad_api43(NULL, 0) == 0);
  assert(tc_api_repr_digest_bad_api43("", 0) == 0);
  printf("api-repr-digest-ok\n");
  return 0;
}
