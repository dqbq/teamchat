/* api-35 unit guard: declared
   Sec-WebSocket-Version judged
   against the HTTP-only origin
   (live shape in
   tests/api35_sec_websocket_version.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/sec_websocket_version_api35.h"

static int bad(const char *req) {
  return tc_api_sec_websocket_version_bad_api35(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty, and not exactly one decimal
     version: garbage, a sign, a fraction, a
     comma list, an inner space, and digits
     mixed with other bytes. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: abc\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: -13\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: 13.0\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: 13, 8\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: 1 3\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: 13a\r\n\r\n")
         == 0);
  /* Lookalike fields are inert, including
     Sec-WebSocket-Key (api-34 judges it) and
     Sec-WebSocket-Version2. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version2: 13\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Sec-WebSocket-Version: 13\r\n\r\n")
         == 0);
  /* One decimal version is bad: 13 today, an
     earlier draft version, a future version,
     any field-name case, OWS around the
     value, a duplicate field carrying the
     version after an empty one, and on POST
     as well as GET. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: 13\r\n\r\n")
         == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: 8\r\n\r\n")
         == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "sec-websocket-version:\t 14 \r\n\r\n")
         == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version:\r\n"
             "Sec-WebSocket-Version: 13\r\n\r\n")
         == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Sec-WebSocket-Version: 13\r\n\r\n")
         == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Sec-WebSocket-Version: 13\r\n")
         == 0);
  /* NULL/empty contract. */
  assert(tc_api_sec_websocket_version_bad_api35(
             NULL, 3) == 1);
  assert(tc_api_sec_websocket_version_bad_api35(
             NULL, 0) == 0);
  assert(tc_api_sec_websocket_version_bad_api35(
             "", 0) == 0);
  printf("api-sec-websocket-version-ok\n");
  return 0;
}
