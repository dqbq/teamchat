/* api-30 unit guard: declared Range judged
   against the partial-content-free origin
   (live shape in tests/api30_range.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/range_api30.h"

static int bad(const char *req) {
  return tc_api_range_bad_api30(req, strlen(req), 1);
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Not one valid byte range set: ignored per
     RFC 9110 14.2 -- empty, garbage, unknown
     unit, reversed spec, zero suffix, missing
     dash, inner space, signed numbers, and
     duplicate fields whose combined value is
     no range set. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Range:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: banana\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: items=0-9\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=9-2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=-0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=5\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=0 - 9\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=+0-9\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=0-9, banana\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=0-9\r\n"
             "Range: bytes=10-19\r\n\r\n") == 0);
  /* If-Range shadows the range: no validator
     here can be shown to match it. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "If-Range: \"x\"\r\n"
             "Range: bytes=0-9\r\n\r\n") == 0);
  /* Non-GET/HEAD methods land as before: the
     entry point passes get_method == 0. */
  assert(tc_api_range_bad_api30(
             "POST /api/post HTTP/1.1\r\n"
             "Range: bytes=0-9\r\n\r\n",
             strlen("POST /api/post HTTP/1.1\r\n"
                    "Range: bytes=0-9\r\n\r\n"),
             0) == 0);
  /* Lookalike field is inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Range-X: bytes=0-9\r\n\r\n") == 0);
  /* One valid byte range set is bad in every
     spec form, any field/unit case, OWS around
     the value and list elements, empty list
     elements tolerated, huge positions judged
     without overflow. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=0-99\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "range:\t BYTES = 100- \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=-500\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=0-0, 10-19,, -1\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=0009-0010\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Range: bytes=99999999999999999999-"
             "100000000000000000000\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Range: bytes=0-9\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_range_bad_api30(NULL, 3, 1) == 1);
  assert(tc_api_range_bad_api30(NULL, 0, 1) == 0);
  assert(tc_api_range_bad_api30("", 0, 1) == 0);
  printf("api-range-ok\n");
  return 0;
}
