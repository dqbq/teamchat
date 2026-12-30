/* api-48 unit guard: declared
   A-IM (live shape in
   tests/api48_a_im.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/a_im_api48.h"
static int bad(const char *req) {
  return tc_api_a_im_bad_api48(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff;q=0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff;q=0.000, diffe;q=0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vc diff\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff,\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: ,vcdiff\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff;;q=1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff;q=2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff;q=1.001\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff;q=0.1234\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff;q=.5\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff;x=1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: \"vcdiff\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM2: vcdiff\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-A-IM: vcdiff\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIM: vcdiff\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nWant-Digest: sha-256\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\na-im:\t VCDIFF;q=0.5 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nA-IM: diffe;q=0, feed;q=1.000\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nA-IM: vcdiff ; q = 0.001\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nA-IM: nope;q=0\r\nA-IM: vcdiff\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nA-IM: vcdiff\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nA-IM: vcdiff\r\n") == 0);
  assert(tc_api_a_im_bad_api48(NULL, 3) == 1);
  assert(tc_api_a_im_bad_api48(NULL, 0) == 0);
  assert(tc_api_a_im_bad_api48("", 0) == 0);
  printf("api-a-im-ok\n");
  return 0;
}
