/* api-39 unit guard: declared
   Early-Data judged against the
   no-early-data origin (live
   shape in
   tests/api39_early_data.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/early_data_api39.h"

static int bad(const char *req) {
  return tc_api_early_data_bad_api39(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty and not exactly "1": "0", garbage,
     "01", a list, a word, an inner space. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data: 0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data: nope\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data: 01\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data: 1, 0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data: true\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data: 1 1\r\n\r\n") == 0);
  /* Lookalike fields are inert, including
     Early-Data2 and X-Early-Data. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data2: 1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Early-Data: 1\r\n\r\n") == 0);
  /* The defined value "1" is bad: any
     field-name case, OWS around it, a
     duplicate field carrying it after an
     empty one, and on POST too. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data: 1\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "early-data:\t 1 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Early-Data:\r\n"
             "Early-Data: 1\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Early-Data: 1\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Early-Data: 1\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_early_data_bad_api39(
             NULL, 3) == 1);
  assert(tc_api_early_data_bad_api39(
             NULL, 0) == 0);
  assert(tc_api_early_data_bad_api39(
             "", 0) == 0);
  printf("api-early-data-ok\n");
  return 0;
}
