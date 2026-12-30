/* security-48 unit guard: valid
   X-Auth-Request-Groups claim (live shape
   in tests/security48_x_auth_request_groups.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_auth_request_groups_security48.h"
static int bad(const char *req) {
  return tc_security48_x_auth_request_groups_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: admin root\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: admins,\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: admins,,mods\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: admins;mods\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: -admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: admins.\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: a..b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: owner@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Group: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups-Extra: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Auth-Request-Groups: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: admins\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-auth-request-groups:\t admins, moderators ,team-1_ops \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Auth-Request-Groups: junk junk\r\nX-Auth-Request-Groups: admins\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Auth-Request-Groups: admins,mods\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Auth-Request-Groups: admins\r\n") == 0);
  assert(tc_security48_x_auth_request_groups_bad(NULL, 3) == 1);
  assert(tc_security48_x_auth_request_groups_bad(NULL, 0) == 0);
  assert(tc_security48_x_auth_request_groups_bad("", 0) == 0);
  printf("security-x-auth-request-groups-ok\n");
  return 0;
}
