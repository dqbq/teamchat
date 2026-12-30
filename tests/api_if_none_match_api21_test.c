/* api-21 unit guard: If-None-Match
   precondition judged (live shape in
   tests/api21_if_none_match.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/if_none_match_api21.h"

static int verdict(const char *req, int get) {
  return tc_api_if_none_match_verdict_api21(
      req, strlen(req), get);
}

int main(void) {
  /* Absent field proceeds, either line ending,
     either method class. */
  assert(verdict("GET /api/rooms HTTP/1.1\r\n"
                 "Host: x\r\n\r\n", 1) == 0);
  assert(verdict("POST /api/post HTTP/1.1\n"
                 "Host: x\n\n", 0) == 0);
  /* A single star matches any current
     representation: 304 for GET, 412 for
     other methods, any field-name case, OWS
     around it. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: *\r\n\r\n", 1) == 304);
  assert(verdict("POST /api/post HTTP/1.1\r\n"
                 "if-none-match:\t * \t\r\n\r\n",
                 0) == 412);
  /* Specific tags can never match a validator
     this server never issued: proceed, strong,
     weak, list, duplicate fields combined,
     either method class. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: \"abc\"\r\n\r\n",
                 1) == 0);
  assert(verdict("POST /api/post HTTP/1.1\r\n"
                 "If-None-Match: W/\"abc\"\r\n\r\n",
                 0) == 0);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: \"a\", \"b\"\r\n\r\n",
                 1) == 0);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: \"a\"\r\n"
                 "If-None-Match: \"b\"\r\n\r\n", 1) == 0);
  /* Empty list elements are ignored; a comma
     inside quotes is part of the tag. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: , \"a,b\" ,\r\n\r\n",
                 1) == 0);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: \"\"\r\n\r\n", 1) == 0);
  /* Malformed shapes are 400: empty field,
     star mixed with a tag, repeated star,
     unquoted tag, unterminated quote, junk
     after an entry, lowercase weak prefix. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match:\r\n\r\n", 1) == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: , ,\r\n\r\n",
                 1) == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: *, \"a\"\r\n\r\n",
                 1) == 400);
  assert(verdict("POST /api/post HTTP/1.1\r\n"
                 "If-None-Match: *\r\n"
                 "If-None-Match: *\r\n\r\n", 0) == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: abc\r\n\r\n",
                 1) == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: \"abc\r\n\r\n",
                 1) == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: \"a\" junk\r\n\r\n",
                 1) == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match: w/\"a\"\r\n\r\n",
                 1) == 400);
  /* Lookalike field and body text are inert. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-None-Match-X: *\r\n\r\n", 1) == 0);
  assert(verdict("POST /api/post HTTP/1.1\r\n"
                 "Host: x\r\n\r\n"
                 "If-None-Match: *\r\n", 0) == 0);
  /* NULL/empty contract. */
  assert(tc_api_if_none_match_verdict_api21(
             NULL, 3, 1) == 400);
  assert(tc_api_if_none_match_verdict_api21(
             NULL, 0, 1) == 0);
  assert(tc_api_if_none_match_verdict_api21(
             "", 0, 0) == 0);
  printf("api-if-none-match-ok\n");
  return 0;
}
