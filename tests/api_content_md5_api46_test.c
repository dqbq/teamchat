/* api-46 unit guard: declared
   Content-MD5 (live shape in
   tests/api46_content_md5.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/content_md5_api46.h"
static int bad(const char *req) {
  return tc_api_content_md5_bad_api46(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: garbage!\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: 1B2M2Y8A sgTpgAmY7PhCfg==\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: \"1B2M2Y8AsgTpgAmY7PhCfg==\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: 1B2M2Y8AsgTpgAmY7PhCfg\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: 1B2M2Y8AsgTpgAmY7PhCfg=\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: 1B2M2Y8AsgTpgAmY7PhCfg===\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: 1B2M2Y8AsgTpgAmY7PhCf-==\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD52: 1B2M2Y8AsgTpgAmY7PhCfg==\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Content-MD5: 1B2M2Y8AsgTpgAmY7PhCfg==\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-Digest: sha-256=:X48E9qOokqqrvdts8nOJRJN3OWDUoyWxBf7kbu9DBPE=:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-Type: text/plain\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: 1B2M2Y8AsgTpgAmY7PhCfg==\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\ncontent-md5:\t Q2hlY2sgSW50ZWdyaXR5IQ== \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nContent-MD5: nope!\r\nContent-MD5: 1B2M2Y8AsgTpgAmY7PhCfg==\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nContent-MD5: 1B2M2Y8AsgTpgAmY7PhCfg==\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nContent-MD5: 1B2M2Y8AsgTpgAmY7PhCfg==\r\n") == 0);
  assert(tc_api_content_md5_bad_api46(NULL, 3) == 1);
  assert(tc_api_content_md5_bad_api46(NULL, 0) == 0);
  assert(tc_api_content_md5_bad_api46("", 0) == 0);
  printf("api-content-md5-ok\n");
  return 0;
}
