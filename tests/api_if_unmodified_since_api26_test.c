/* api-26 unit guard: declared
   If-Unmodified-Since judged against the
   validator-free origin (live shape in
   tests/api26_if_unmodified_since.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/if_unmodified_since_api26.h"

static int bad(const char *req) {
  return tc_api_if_unmodified_since_bad_api26(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Not one valid HTTP-date: ignored per
     RFC 9110 13.1.4 -- empty, garbage, an
     impossible day, a bad month, a bad time,
     a missing GMT, and duplicate fields whose
     combined value is no date. */
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: yesterday\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Sun, 31 Feb 1994 "
             "08:49:37 GMT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Sun, 06 Xxx 1994 "
             "08:49:37 GMT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Sun, 06 Nov 1994 "
             "25:49:37 GMT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Sun, 06 Nov 1994 "
             "08:49:37 UTC\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n"
             "If-Unmodified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n\r\n") == 0);
  /* If-Match shadows the precondition
     (RFC 9110 13.2.2), whatever its value;
     the api-20 arm judges If-Match itself. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "If-Match: *\r\n"
             "If-Unmodified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n\r\n") == 0);
  /* Lookalike field is inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since-X: Sun, 06 Nov "
             "1994 08:49:37 GMT\r\n\r\n") == 0);
  /* One valid HTTP-date is bad in all three
     formats a recipient must parse, any field
     case, OWS around the value, leap day and
     leap second included. */
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "if-unmodified-since:\t Wed, 21 Oct "
             "2015 07:28:00 GMT \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Sunday, "
             "06-Nov-94 08:49:37 GMT\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Wednesday, "
             "21-Oct-15 07:28:00 GMT\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Sun Nov  6 "
             "08:49:37 1994\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Wed Oct 21 "
             "07:28:00 2015\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "If-Unmodified-Since: Thu, 29 Feb 2024 "
             "23:59:60 GMT\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "If-Unmodified-Since: Sun, 06 Nov 1994 "
             "08:49:37 GMT\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_if_unmodified_since_bad_api26(
             NULL, 3) == 1);
  assert(tc_api_if_unmodified_since_bad_api26(
             NULL, 0) == 0);
  assert(tc_api_if_unmodified_since_bad_api26(
             "", 0) == 0);
  printf("api-if-unmodified-since-ok\n");
  return 0;
}
