/* api-34 unit guard: declared
   Sec-WebSocket-Key judged against
   the HTTP-only origin (live shape
   in tests/api34_sec_websocket_key.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/sec_websocket_key_api34.h"

static int bad(const char *req) {
  return tc_api_sec_websocket_key_bad_api34(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty, and not exactly one valid key: a
     short value, a 17-byte nonce (one pad
     byte), no padding, three padding bytes,
     a non-base64 byte, non-zero pad bits in
     the final sextet, an inner space, and
     two keys in one field. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZXM=\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25j===\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25j*Q==\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZR==\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25j Q==\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ==, "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
         == 0);
  /* Lookalike fields are inert, including
     Sec-WebSocket-Version2 and the Hixie-era
     Sec-WebSocket-Key2. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version2: 13\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key2: "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
         == 0);
  /* One valid key is bad: the RFC 6455
     sample nonce, an all-zero nonce, a nonce
     using '+' and '/', any field-name case,
     OWS around the value, a duplicate field
     carrying the key after an empty one,
     and on POST as well as GET. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
         == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "AAAAAAAAAAAAAAAAAAAAAA==\r\n\r\n")
         == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "sec-websocket-key:\t "
             "+/+//+/+//+/+//+/+//+w== \r\n\r\n")
         == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Key:\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
         == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n\r\n")
         == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Sec-WebSocket-Key: "
             "dGhlIHNhbXBsZSBub25jZQ==\r\n")
         == 0);
  /* NULL/empty contract. */
  assert(tc_api_sec_websocket_key_bad_api34(
             NULL, 3) == 1);
  assert(tc_api_sec_websocket_key_bad_api34(
             NULL, 0) == 0);
  assert(tc_api_sec_websocket_key_bad_api34(
             "", 0) == 0);
  printf("api-sec-websocket-key-ok\n");
  return 0;
}
