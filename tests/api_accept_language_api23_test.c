/* api-23 unit guard: declared Accept-Language
   judged against English, the only language
   authored (live shape in
   tests/api23_accept_language.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/accept_language_api23.h"

static int bad(const char *req) {
  return tc_api_accept_language_bad_api23(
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
             "Accept-Language:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: , ,\r\n\r\n") == 0);
  /* Other languages only: the English default
     is still served (RFC 9110 12.5.4 lets an
     origin disregard the field), so a
     Bangla-only browser is never refused. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: bn-BD, bn;q=0.9\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: fr;q=0\r\n\r\n") == 0);
  /* A dialect exclusion does not exclude
     English itself (basic filtering). */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en-GB;q=0\r\n"
             "\r\n") == 0);
  /* English or star at q>0 allows, any field
     or range case, OWS around the weight. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en-US, en;q=0.9\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "accept-language:\t EN ; q=0.5 \r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: *\r\n\r\n") == 0);
  /* A specific en entry wins over a star
     exclusion, in either order and across
     duplicate fields combined. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: *;q=0, en\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en;q=0.001\r\n"
             "Accept-Language: *;q=0\r\n\r\n") == 0);
  /* English explicitly excluded is bad:
     directly, by a bare star exclusion, and
     when a star allows but en excludes. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en;q=0\r\n"
             "\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Accept-Language: bn, *;q=0.000\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: *, en;q=0\r\n"
             "\r\n") == 1);
  /* Malformed shapes are bad: out-of-grammar
     q, duplicate q, a non-q parameter, a
     parameter with no range, a digit-led or
     underscored or empty-subtag range, a
     dangling separator. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en;q=2\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en;q=0.1234\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en;q=1;q=0\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: bn;level=1\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: ;q=0\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: 1n\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en_GB\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en--GB\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en-\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language: en;\r\n\r\n") == 1);
  /* Lookalike field and body text are inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept-Language-X: en;q=0\r\n"
             "\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Accept-Language: en;q=0\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_accept_language_bad_api23(
             NULL, 3) == 1);
  assert(tc_api_accept_language_bad_api23(
             NULL, 0) == 0);
  assert(tc_api_accept_language_bad_api23(
             "", 0) == 0);
  printf("api-accept-language-ok\n");
  return 0;
}
