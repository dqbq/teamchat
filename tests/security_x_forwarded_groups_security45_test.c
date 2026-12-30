/* security-45 unit guard: valid
   X-Forwarded-Groups claim (live shape
   in tests/security45_x_forwarded_groups.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/security/x_forwarded_groups_security45.h"
static int bad(const char *req) {
  return tc_security45_x_forwarded_groups_bad(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups:  \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: admin root\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: admins,\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: admins,,mods\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: admins;mods\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: -admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: admins.\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: a..b\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: owner@example.com\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Group: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups-Extra: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-X-Forwarded-Groups: admins\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-For: 1.2.3.4\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: admins\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nx-forwarded-groups:\t admins, moderators ,team-1_ops \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nX-Forwarded-Groups: junk junk\r\nX-Forwarded-Groups: admins\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nX-Forwarded-Groups: admins,mods\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nX-Forwarded-Groups: admins\r\n") == 0);
  assert(tc_security45_x_forwarded_groups_bad(NULL, 3) == 1);
  assert(tc_security45_x_forwarded_groups_bad(NULL, 0) == 0);
  assert(tc_security45_x_forwarded_groups_bad("", 0) == 0);
  printf("security-x-forwarded-groups-ok\n");
  return 0;
}
