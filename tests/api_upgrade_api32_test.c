/* api-32 unit guard: declared Upgrade judged
   against the HTTP-only origin (live shape
   in tests/api32_upgrade.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/upgrade_api32.h"

static int bad(const char *req) {
  return tc_api_upgrade_bad_api32(req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* Not one valid protocol list: empty, only
     commas/OWS, a quoted name, an inner
     space, a parameter, an empty version,
     an empty name, two slashes, and a list
     with one bad element among good ones. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: , ,\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: \"h2c\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: h2 c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: h2c;q=1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: h2c/\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: /1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: h2c/1/2\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: h2c, bad name\r\n"
             "\r\n") == 0);
  /* Lookalike fields are inert, including
     the security-23 field. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade-Insecure-Requests: 1\r\n"
             "\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "X-Upgrade: h2c\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrades: h2c\r\n\r\n") == 0);
  /* One valid protocol list is bad: single
     name, name/version, several protocols,
     any field-name case, OWS around
     elements, empty list elements
     tolerated, token punctuation, a
     duplicate field carrying the valid
     list, and on POST as well as GET. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: h2c\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: websocket\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "upgrade:\t TLS/1.2 , h2c \r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: ,, h2c,, \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade: X_1.2+3\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Upgrade:\r\n"
             "Upgrade: h2c\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Upgrade: h2c\r\n\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Upgrade: h2c\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_upgrade_bad_api32(NULL, 3) == 1);
  assert(tc_api_upgrade_bad_api32(NULL, 0) == 0);
  assert(tc_api_upgrade_bad_api32("", 0) == 0);
  printf("api-upgrade-ok\n");
  return 0;
}
