/* api-36 unit guard: declared
   Sec-WebSocket-Protocol judged
   against the HTTP-only origin
   (live shape in
   tests/api36_sec_websocket_protocol.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/sec_websocket_protocol_api36.h"

static int bad(const char *req) {
  return tc_api_sec_websocket_protocol_bad_api36(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty, empty elements only, and not one
     valid subprotocol list: a quoted name,
     an inner space, a parameter, a slash. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: , ,\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: \"chat\"\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: my chat\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: chat;v=1\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: chat/1\r\n\r\n")
         == 0);
  /* Lookalike fields are inert, including
     Sec-WebSocket-Version (api-35 judges it)
     and Sec-WebSocket-Protocol2. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Version: 13\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol2: chat\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Sec-WebSocket-Protocol: chat\r\n\r\n")
         == 0);
  /* One valid list is bad: one subprotocol,
     several, tchar punctuation, any
     field-name case, OWS and empty elements
     around tokens, a duplicate field
     carrying the list after an empty one,
     and on POST as well as GET. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: chat\r\n\r\n")
         == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: chat, superchat\r\n\r\n")
         == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "sec-websocket-protocol:\t v10.stomp ,"
             " wamp.2.json \r\n\r\n")
         == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: , chat,\r\n\r\n")
         == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol:\r\n"
             "Sec-WebSocket-Protocol: chat\r\n\r\n")
         == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: chat\r\n\r\n")
         == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Sec-WebSocket-Protocol: chat\r\n")
         == 0);
  /* NULL/empty contract. */
  assert(tc_api_sec_websocket_protocol_bad_api36(
             NULL, 3) == 1);
  assert(tc_api_sec_websocket_protocol_bad_api36(
             NULL, 0) == 0);
  assert(tc_api_sec_websocket_protocol_bad_api36(
             "", 0) == 0);
  printf("api-sec-websocket-protocol-ok\n");
  return 0;
}
