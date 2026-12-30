/* api-55 unit guard: declared
   Destination (live shape in
   tests/api55_destination.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/destination_api55.h"
static int bad(const char *req) {
  return tc_api_destination_bad_api55(req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: /relative\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: http:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: \"http://x/y\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: <http://x/y>\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: http://x/y#frag\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: http://x/y junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination2: http://x/y\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Destination: http://x/y\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOverwrite: T\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nDestination: http://x/y\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\ndestination:\t https://x/y?q=1 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nDestination: HTTP://X/Y\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nDestination: junk\r\nDestination: http://x/y\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nDestination: http://x/y\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nDestination: http://x/y\r\n") == 0);
  assert(tc_api_destination_bad_api55(NULL, 3) == 1);
  assert(tc_api_destination_bad_api55(NULL, 0) == 0);
  assert(tc_api_destination_bad_api55("", 0) == 0);
  printf("api-destination-ok\n");
  return 0;
}
