/* api-19 unit guard: Accept judged against the
   offered type (live shape in
   tests/api19_accept.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/accept_api19.h"

static int bad(const char *req, const char *offered) {
  return tc_api_accept_bad_api19(req, strlen(req),
                                 offered);
}

int main(void) {
  const char *plain = "text/plain";
  const char *html = "text/html";
  /* Absent Accept allows either offered type. */
  assert(!bad("GET /api/rooms HTTP/1.1\r\n"
              "Host: x\r\n\r\n", plain));
  assert(!bad("GET / HTTP/1.1\r\nHost: x\r\n\r\n",
              html));
  /* Wildcards and exact matches allow. */
  assert(!bad("GET / HTTP/1.1\r\nAccept: */*\r\n\r\n",
              plain));
  assert(!bad("GET / HTTP/1.1\r\n"
              "Accept: text/*\r\n\r\n", html));
  assert(!bad("GET / HTTP/1.1\r\n"
              "accept: TEXT/PLAIN\r\n\r\n", plain));
  assert(!bad("GET / HTTP/1.1\r\nAccept: "
              "application/json, text/plain;q=0.5"
              "\r\n\r\n", plain));
  /* Browser page shape allows text/html. */
  assert(!bad("GET / HTTP/1.1\r\nAccept: text/html,"
              "application/xhtml+xml,application/"
              "xml;q=0.9,*/*;q=0.8\r\n\r\n", html));
  /* Non-q parameters are ignored, q still read. */
  assert(!bad("GET / HTTP/1.1\r\nAccept: "
              "text/html;level=1;q=0.7\r\n\r\n",
              html));
  /* No matching range refuses: json-only client,
     and text/plain does not satisfy the page. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: application/json\r\n\r\n",
             plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: text/plain\r\n\r\n", html));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: image/png, image/jpeg\r\n\r\n",
             plain));
  /* Specificity: exact q=0 beats wildcard allow;
     exact allow beats type-star q=0. */
  assert(bad("GET / HTTP/1.1\r\nAccept: "
             "text/plain;q=0, */*;q=0.5\r\n\r\n",
             plain));
  assert(bad("GET / HTTP/1.1\r\nAccept: "
             "text/*;q=0.000, */*\r\n\r\n", plain));
  assert(!bad("GET / HTTP/1.1\r\nAccept: "
              "text/*;q=0, text/plain;q=0.001"
              "\r\n\r\n", plain));
  /* Duplicate fields combine as one list. */
  assert(!bad("GET / HTTP/1.1\r\n"
              "Accept: application/json\r\n"
              "Accept: text/plain\r\n\r\n", plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: */*\r\n"
             "Accept: text/plain;q=0\r\n\r\n",
             plain));
  /* Malformed shapes refuse, never guess. */
  assert(bad("GET / HTTP/1.1\r\nAccept:\r\n\r\n",
             plain));
  assert(bad("GET / HTTP/1.1\r\nAccept: \r\n\r\n",
             plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: textplain\r\n\r\n", plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: */plain\r\n\r\n", plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: text/plain;q=2\r\n\r\n",
             plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: text/plain;q=0.1234\r\n\r\n",
             plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: text/plain;q=1.001\r\n\r\n",
             plain));
  assert(bad("GET / HTTP/1.1\r\nAccept: "
             "text/plain;q=0.5;q=0.6\r\n\r\n",
             plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: text/plain,\r\n\r\n", plain));
  assert(bad("GET / HTTP/1.1\r\n"
             "Accept: ,text/plain\r\n\r\n", plain));
  assert(bad("GET / HTTP/1.1\r\nAccept: "
             "text/plain;level\r\n\r\n", plain));
  /* Lookalike field and body text are inert. */
  assert(!bad("GET / HTTP/1.1\r\n"
              "X-Accept: application/json\r\n\r\n",
              plain));
  assert(!bad("POST /api/post HTTP/1.1\r\n"
              "Host: x\r\n\r\n"
              "Accept: application/json", plain));
  /* LF-only framing scans the same way. */
  assert(bad("GET / HTTP/1.1\n"
             "Accept: application/json\n\n", plain));
  /* Unverifiable inputs refuse; empty read is the
     request-line guard's, not this module's. */
  assert(tc_api_accept_bad_api19(NULL, 3, plain));
  assert(!tc_api_accept_bad_api19(NULL, 0, plain));
  assert(!bad("", plain));
  assert(bad("GET / HTTP/1.1\r\n\r\n", NULL));
  assert(bad("GET / HTTP/1.1\r\n\r\n", "textplain"));
  printf("api-accept-api19-ok\n");
  return 0;
}
