/* api-41 unit guard: declared TE
   judged against the no-transfer-
   coding origin (live shape in
   tests/api41_te.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/te_api41.h"

static int bad(const char *req) {
  return tc_api_te_bad_api41(req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Empty and OWS-only name no coding. */
  assert(bad("GET / HTTP/1.1\r\n"
             "TE:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: \t \r\n\r\n") == 0);
  /* Trailers-only is honoured by sending
     none: bare, any case, parameters, and
     empty list elements around it. */
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: trailers\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "te: Trailers;q=0\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: , trailers ,\r\n\r\n") == 0);
  /* Lookalike fields are inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "TE2: gzip\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-TE: gzip\r\n\r\n") == 0);
  /* Unreadable values name no coding: quoted,
     inner space, junk after the token. */
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: \"gzip\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: gzip junk\r\n\r\n") == 0);
  /* A declared coding is bad: any field-name
     case, parameters, mixed with trailers,
     a duplicate field carrying it after a
     trailers-only one, and on POST too. */
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: gzip\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "te:\t deflate;q=0.5 \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: trailers, compress\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: chunked\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "TE: trailers\r\n"
             "TE: gzip\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "TE: gzip\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "TE: gzip\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_te_bad_api41(NULL, 3) == 1);
  assert(tc_api_te_bad_api41(NULL, 0) == 0);
  assert(tc_api_te_bad_api41("", 0) == 0);
  printf("api-te-ok\n");
  return 0;
}
