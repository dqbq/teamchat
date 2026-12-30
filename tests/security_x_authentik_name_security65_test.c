/* security-65 unit guard: valid
   X-Authentik-Name claim
   (live shape in
   tests/security65_x_authentik_name.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_authentik_name_security65.h"
static int bad(const char *req) {
  return tc_security65_x_authentik_name_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice123\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: alice@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice_Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice  Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: \"Alice Smith\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice, Bob\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: -Alice\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Names: Alice Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name-Extra: Alice Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Authentik-Name: Alice Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Meta-Outpost: authentik-outpost\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice Smith\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-authentik-name:\t Alice Smith \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Mary-Jane O'Brien Jr.\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: junk123\r\nX-Authentik-Name: Alice Smith\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Authentik-Name: Alice Smith\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Authentik-Name: Alice Smith\r\n") == 0);
  assert(tc_security65_x_authentik_name_bad(NULL, 3) == 1);
  assert(tc_security65_x_authentik_name_bad(NULL, 0) == 0);
  assert(tc_security65_x_authentik_name_bad("", 0) == 0);
  printf("security-x-authentik-name-ok\n");
  return 0;
}
