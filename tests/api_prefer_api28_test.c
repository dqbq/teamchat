/* api-28 unit guard: declared
   Prefer judged against the
   preference-free origin (live shape in
   tests/api28_prefer.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/prefer_api28.h"

static int bad(const char *req) {
  return tc_api_prefer_bad_api28(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty field declares no preference: bare,
     OWS-only, and duplicate empties. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Prefer:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Prefer:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Prefer:\r\n"
             "Prefer: \r\n\r\n") == 0);
  /* Lookalike fields are inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Prefer-X: return=minimal\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Prefer: return=minimal\r\n"
             "\r\n") == 0);
  /* Any non-empty value is bad: a named
     algorithm, any field case, OWS around
     the value, a malformed value, and a
     duplicate pair where one is non-empty. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Prefer: return=minimal\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "prefer:\t respond-async \r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Prefer: garbage\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Prefer:\r\n"
             "Prefer: return=minimal\r\n"
             "\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Prefer: return=minimal\r\n")
         == 0);
  /* NULL/empty contract. */
  assert(tc_api_prefer_bad_api28(
             NULL, 3) == 1);
  assert(tc_api_prefer_bad_api28(
             NULL, 0) == 0);
  assert(tc_api_prefer_bad_api28(
             "", 0) == 0);
  printf("api-prefer-ok\n");
  return 0;
}
