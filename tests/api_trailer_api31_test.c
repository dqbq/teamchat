/* api-31 unit guard: declared Trailer judged
   against the trailer-section-free origin
   (live shape in tests/api31_trailer.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/trailer_api31.h"

static int bad(const char *req) {
  return tc_api_trailer_bad_api31(req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Not one valid field-name list: empty,
     only commas/OWS, a quoted name, an inner
     space, an "=" parameter, a colon inside
     the value, and a list with one bad
     element among good ones. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: , ,\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: \"X-Checksum\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: X Checksum\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: X-Checksum=abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: X-Checksum: abc\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: X-Checksum, bad name\r\n"
             "\r\n") == 0);
  /* Lookalike fields are inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer-X: X-Checksum\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailers: X-Checksum\r\n\r\n") == 0);
  /* One valid field-name list is bad: single
     name, several names, any field-name case,
     OWS around elements, empty list elements
     tolerated, token punctuation, a duplicate
     field carrying the valid list, and on
     POST as well as GET. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: X-Checksum\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "trailer:\t X-Checksum , Expires \r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: ,, X-Sig,, \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer: X_1.2+3\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Trailer:\r\n"
             "Trailer: X-Checksum\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Trailer: X-Checksum\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Trailer: X-Checksum\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_trailer_bad_api31(NULL, 3) == 1);
  assert(tc_api_trailer_bad_api31(NULL, 0) == 0);
  assert(tc_api_trailer_bad_api31("", 0) == 0);
  printf("api-trailer-ok\n");
  return 0;
}
