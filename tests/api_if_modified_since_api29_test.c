/* api-29 unit guard: declared
   If-Modified-Since judged against the
   validator-free origin (live shape in
   tests/api29_if_modified_since.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/if_modified_since_api29.h"

static int bad(const char *req) {
  return tc_api_if_modified_since_bad_api29(
      req, strlen(req), 1);
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Not one valid HTTP-date: ignored per
     RFC 9110 13.1.3 -- empty, garbage, an
     impossible day, a bad month, a bad time,
     a missing GMT, and duplicate fields whose
     combined value is no date. */
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: yesterday\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Sun, 31 Feb 1994 "
             "08:49:37 GMT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Sun, 06 Xxx 1994 "
             "08:49:37 GMT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Sun, 06 Nov 1994 "
             "25:49:37 GMT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Sun, 06 Nov 1994 "
             "08:49:37 UTC\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n"
             "If-Modified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n\r\n") == 0);
  /* If-None-Match shadows the precondition
     (RFC 9110 13.2.2), whatever its value;
     the api-21 arm judges If-None-Match
     itself. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "If-None-Match: \"x\"\r\n"
             "If-Modified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n\r\n") == 0);
  /* Non-GET/HEAD methods MUST ignore the
     precondition (RFC 9110 13.1.3): the
     entry point passes get_method == 0. */
  assert(tc_api_if_modified_since_bad_api29(
             "POST /api/post HTTP/1.1\r\n"
             "If-Modified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n\r\n",
             strlen("POST /api/post HTTP/1.1\r\n"
                    "If-Modified-Since: Sun, 06 Nov "
                    "1994 08:49:37 GMT\r\n\r\n"),
             0) == 0);
  /* Lookalike field is inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since-X: Sun, 06 Nov "
             "1994 08:49:37 GMT\r\n\r\n") == 0);
  /* One valid HTTP-date is bad in all three
     formats a recipient must parse, any field
     case, OWS around the value, leap day and
     leap second included. */
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "if-modified-since:\t Wed, 21 Oct "
             "2015 07:28:00 GMT \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Sunday, "
             "06-Nov-94 08:49:37 GMT\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Wednesday, "
             "21-Oct-15 07:28:00 GMT\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Sun Nov  6 "
             "08:49:37 1994\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Wed Oct 21 "
             "07:28:00 2015\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Modified-Since: Thu, 29 Feb 2024 "
             "23:59:60 GMT\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "If-Modified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_if_modified_since_bad_api29(
             NULL, 3, 1) == 1);
  assert(tc_api_if_modified_since_bad_api29(
             NULL, 0, 1) == 0);
  assert(tc_api_if_modified_since_bad_api29(
             "", 0, 1) == 0);
  printf("api-if-modified-since-ok\n");
  return 0;
}
