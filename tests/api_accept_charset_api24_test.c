/* api-24 unit guard: declared Accept-Charset
   judged against UTF-8, the only charset
   authored (live shape in
   tests/api24_accept_charset.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/accept_charset_api24.h"

static int bad(const char *req) {
  return tc_api_accept_charset_bad_api24(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* An empty field declares no exclusion. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: , ,\r\n\r\n") == 0);
  /* Other charsets only: the UTF-8 default
     is still served (only an explicit
     exclusion is refused, api-22/23 rule). */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: iso-8859-1, "
             "windows-1252;q=0.9\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: iso-8859-1;q=0\r\n"
             "\r\n") == 0);
  /* UTF-8 or star at q>0 allows, any field
     or charset case, OWS around the weight;
     the utf8 alias folds the same. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: UTF-8;q=0.9\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "accept-charset:\t utf8 ; q=0.5 \r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: *\r\n\r\n") == 0);
  /* A specific utf-8 entry wins over a star
     exclusion, in either order and across
     duplicate fields combined. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: *;q=0, utf-8\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf8;q=0.001\r\n"
             "Accept-Charset: *;q=0\r\n\r\n") == 0);
  /* UTF-8 explicitly excluded is bad:
     directly, by alias, by a bare star
     exclusion, and when a star allows but
     utf-8 excludes. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf-8;q=0\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf8;q=0.000\r\n"
             "\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Accept-Charset: iso-8859-1, "
             "*;q=0.000\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: *, utf-8;q=0\r\n"
             "\r\n") == 1);
  /* Malformed shapes are bad: out-of-grammar
     q, duplicate q, a non-q parameter, a
     parameter with no charset, a non-token
     charset, a dangling separator. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf-8;q=2\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf-8;q=0.1234\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf-8;q=1;q=0\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: iso-8859-1;level=1\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: ;q=0\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf@8\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf 8\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset: utf-8;\r\n\r\n") == 1);
  /* Lookalike field and body text are inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Charset-X: utf-8;q=0\r\n"
             "\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Accept-Charset: utf-8;q=0\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_accept_charset_bad_api24(
             NULL, 3) == 1);
  assert(tc_api_accept_charset_bad_api24(
             NULL, 0) == 0);
  assert(tc_api_accept_charset_bad_api24(
             "", 0) == 0);
  printf("api-accept-charset-ok\n");
  return 0;
}
