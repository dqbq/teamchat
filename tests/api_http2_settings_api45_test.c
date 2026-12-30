/* api-45 unit guard: declared
   HTTP2-Settings (live shape in
   tests/api45_http2_settings.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/http2_settings_api45.h"
static int bad(const char *req) {
  return tc_api_http2_settings_bad_api45(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: garbage!\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: AAMA AABk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: \"AAMAAABk\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: AAMAAABk==\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: AAMAA\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: AAMA\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: AAMAAABkAA\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings2: AAMAAABk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-HTTP2-Settings: AAMAAABk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nUpgrade: h2c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nConnection: HTTP2-Settings\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: AAMAAABk\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nhttp2-settings:\t AAMAAABkAAQAAP__ \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nHTTP2-Settings: nope!\r\nHTTP2-Settings: AAMAAABk\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHTTP2-Settings: AAMAAABk\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nHTTP2-Settings: AAMAAABk\r\n") == 0);
  assert(tc_api_http2_settings_bad_api45(NULL, 3) == 1);
  assert(tc_api_http2_settings_bad_api45(NULL, 0) == 0);
  assert(tc_api_http2_settings_bad_api45("", 0) == 0);
  printf("api-http2-settings-ok\n");
  return 0;
}
