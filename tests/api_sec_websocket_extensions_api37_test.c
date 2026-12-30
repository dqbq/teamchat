/* api-37 unit guard: declared
   Sec-WebSocket-Extensions judged
   against the HTTP-only origin
   (live shape in
   tests/api37_sec_websocket_extensions.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/sec_websocket_extensions_api37.h"

static int bad(const char *req) {
  return tc_api_sec_websocket_extensions_bad_api37(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty, empty elements only, and not one
     valid extension list: a quoted name, an
     inner space, a slash, a nameless
     parameter, an unterminated quoted value. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: , ,\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: \"deflate\""
             "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: my ext"
             "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: ext/1"
             "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: ext; =1"
             "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: ext; a=\"x"
             "\r\n\r\n") == 0);
  /* Lookalike fields are inert, including
     Sec-WebSocket-Protocol (api-36 judges it)
     and Sec-WebSocket-Extensions2. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Protocol: chat\r\n\r\n")
         == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions2: deflate"
             "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Sec-WebSocket-Extensions: deflate"
             "\r\n\r\n") == 0);
  /* One valid list is bad: one extension,
     parameters (bare, token and quoted
     values), several extensions, any
     field-name case, OWS and empty elements
     around tokens, a duplicate field
     carrying the list after an empty one,
     and on POST as well as GET. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: "
             "permessage-deflate\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: "
             "permessage-deflate; "
             "client_max_window_bits\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "sec-websocket-extensions:\t "
             "permessage-deflate; server_no_context_"
             "takeover; client_max_window_bits=12 , "
             "x-custom; mode=\"a b\" \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: , "
             "permessage-deflate,\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions:\r\n"
             "Sec-WebSocket-Extensions: "
             "permessage-deflate\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Sec-WebSocket-Extensions: "
             "permessage-deflate\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Sec-WebSocket-Extensions: "
             "permessage-deflate\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_sec_websocket_extensions_bad_api37(
             NULL, 3) == 1);
  assert(tc_api_sec_websocket_extensions_bad_api37(
             NULL, 0) == 0);
  assert(tc_api_sec_websocket_extensions_bad_api37(
             "", 0) == 0);
  printf("api-sec-websocket-extensions-ok\n");
  return 0;
}
