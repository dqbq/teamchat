/* security-62 unit guard: valid
   X-Authentik-Groups claim
   (live shape in
   tests/security62_x_authentik_groups.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_authentik_groups_security62.h"
static int bad(const char *req) {
  return tc_security62_x_authentik_groups_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: admin team\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: admins,\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: ,admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: admins,,mods\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: admins;mods\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: admins@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: \"admins\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: -admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: admins-\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: ad..mins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Group: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups-Extra: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Authentik-Groups: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Name: Alice Smith\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: admins\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-authentik-groups:\t admins, moderators \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: admins|moderators\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: a\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Authentik-Groups: junk junk\r\nX-Authentik-Groups: ops_team-1\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Authentik-Groups: admins\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Authentik-Groups: admins\r\n") == 0);
  assert(tc_security62_x_authentik_groups_bad(NULL, 3) == 1);
  assert(tc_security62_x_authentik_groups_bad(NULL, 0) == 0);
  assert(tc_security62_x_authentik_groups_bad("", 0) == 0);
  printf("security-x-authentik-groups-ok\n");
  return 0;
}
