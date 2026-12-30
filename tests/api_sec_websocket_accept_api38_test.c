/* api-38 unit guard: declared
   Sec-WebSocket-Accept judged
   against the HTTP-only origin
   (live shape in
   tests/api38_sec_websocket_accept.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/sec_websocket_accept_api38.h"

static int bad(const char *req) {
  return tc_api_sec_websocket_accept_bad_api38(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty and not one valid proof: garbage,
     wrong length, double padding, no padding,
     non-zero pad bits, an inner space. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept: nope\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo==\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOp=\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xO =\r\n\r\n")
         == 0);
  /* Lookalike fields are inert, including
     Sec-WebSocket-Key (api-34 judges it)
     and Sec-WebSocket-Accept2. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept2: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n")
         == 0);
  /* One valid proof is bad: the RFC 6455
     example, any field-name case, OWS around
     it, a duplicate field carrying the proof
     after an empty one, and on POST too. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n")
         == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "sec-websocket-accept:\t "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo= \r\n\r\n")
         == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Accept:\r\n"
             "Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n")
         == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n\r\n")
         == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Sec-WebSocket-Accept: "
             "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_sec_websocket_accept_bad_api38(
             NULL, 3) == 1);
  assert(tc_api_sec_websocket_accept_bad_api38(
             NULL, 0) == 0);
  assert(tc_api_sec_websocket_accept_bad_api38(
             "", 0) == 0);
  printf("api-sec-websocket-accept-ok\n");
  return 0;
}
