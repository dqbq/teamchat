/* api-20 unit guard: If-Match precondition
   judged (live shape in
   tests/api20_if_match.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/if_match_api20.h"

static int verdict(const char *req) {
  return tc_api_if_match_verdict_api20(req,
                                       strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(verdict("GET /api/rooms HTTP/1.1\r\n"
                 "Host: x\r\n\r\n") == 0);
  assert(verdict("GET /api/rooms HTTP/1.1\n"
                 "Host: x\n\n") == 0);
  /* A single star matches any current
     representation: proceeds, any field-name
     case, OWS around it. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: *\r\n\r\n") == 0);
  assert(verdict("POST /api/post HTTP/1.1\r\n"
                 "if-match:\t * \t\r\n\r\n") == 0);
  /* Specific tags can never match a validator
     this server never issued: 412, strong,
     weak, list, duplicate fields combined. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: \"abc\"\r\n\r\n") == 412);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: W/\"abc\"\r\n\r\n") == 412);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: \"a\", \"b\"\r\n\r\n") == 412);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: \"a\"\r\n"
                 "If-Match: \"b\"\r\n\r\n") == 412);
  /* Empty list elements are ignored; a comma
     inside quotes is part of the tag. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: , \"a,b\" ,\r\n\r\n") == 412);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: \"\"\r\n\r\n") == 412);
  /* Malformed shapes are 400: empty field,
     star mixed with a tag, repeated star,
     unquoted tag, unterminated quote, junk
     after an entry, lowercase weak prefix. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match:\r\n\r\n") == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: , ,\r\n\r\n") == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: *, \"a\"\r\n\r\n") == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: *\r\n"
                 "If-Match: *\r\n\r\n") == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: abc\r\n\r\n") == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: \"abc\r\n\r\n") == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: \"a\" junk\r\n\r\n") == 400);
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match: w/\"a\"\r\n\r\n") == 400);
  /* Lookalike field and body text are inert. */
  assert(verdict("GET / HTTP/1.1\r\n"
                 "If-Match-X: \"a\"\r\n\r\n") == 0);
  assert(verdict("POST /api/post HTTP/1.1\r\n"
                 "Host: x\r\n\r\n"
                 "If-Match: \"a\"\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_if_match_verdict_api20(NULL, 3) == 400);
  assert(tc_api_if_match_verdict_api20(NULL, 0) == 0);
  assert(tc_api_if_match_verdict_api20("", 0) == 0);
  printf("api-if-match-ok\n");
  return 0;
}
