/* route_guard unit test (security-02): exact path match, prefix
   rejection, query separation, 404 vs 405 verdicts. Pure logic;
   the server wiring slice must keep these verdicts. */
#include <stdio.h>
#include "../src/security/route_guard.h"

static int fails = 0;
#define CHECK(cond) do { if (!(cond)) { \
  printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } } while (0)

int main(void) {
  /* Exact matches, with and without a query string. */
  CHECK(tc_security_route_exact("/api/rooms", "/api/rooms"));
  CHECK(tc_security_route_exact("/api/messages?room=upgrade-lab",
                                "/api/messages"));
  CHECK(tc_security_route_exact("/", "/"));
  CHECK(tc_security_route_exact("/?room=agi-lab", "/"));

  /* Prefix/suffix/trailing-slash variants never reach a handler:
     this is the /api/roomsXYZ hole test-02 #597 pinned. */
  CHECK(!tc_security_route_exact("/api/roomsXYZ", "/api/rooms"));
  CHECK(!tc_security_route_exact("/api/rooms/", "/api/rooms"));
  CHECK(!tc_security_route_exact("/api/room", "/api/rooms"));
  CHECK(!tc_security_route_exact("/x/api/rooms", "/api/rooms"));
  CHECK(!tc_security_route_exact("//api/rooms", "/api/rooms"));

  /* No decoding aliases, no fragment/space/control smuggling. */
  CHECK(!tc_security_route_exact("/api%2Frooms", "/api/rooms"));
  CHECK(!tc_security_route_exact("/api/rooms#x", "/api/rooms"));
  CHECK(!tc_security_route_exact("/api/ro oms", "/api/ro oms"));
  CHECK(!tc_security_route_exact("/api/rooms\t", "/api/rooms"));

  /* Malformed inputs fail closed. */
  CHECK(!tc_security_route_exact(NULL, "/api/rooms"));
  CHECK(!tc_security_route_exact("/api/rooms", NULL));
  CHECK(!tc_security_route_exact("", "/api/rooms"));
  CHECK(!tc_security_route_exact("/api/rooms", ""));
  CHECK(!tc_security_route_exact("/api/rooms", "api/rooms"));

  /* Verdicts: unknown path 404 even with the right method, known
     path wrong method 405, methods case sensitive. */
  CHECK(tc_security_route_check("/api/rooms", "/api/rooms",
                                "GET", "GET") == TC_ROUTE_OK);
  CHECK(tc_security_route_check("/api/post", "/api/post",
                                "POST", "POST") == TC_ROUTE_OK);
  CHECK(tc_security_route_check("/api/roomsXYZ", "/api/rooms",
                                "GET", "GET") == TC_ROUTE_NOT_FOUND);
  CHECK(tc_security_route_check("/nope", "/api/rooms",
                                "GET", "GET") == TC_ROUTE_NOT_FOUND);
  CHECK(tc_security_route_check("/api/post", "/api/post",
                                "PUT", "POST")
        == TC_ROUTE_METHOD_NOT_ALLOWED);
  CHECK(tc_security_route_check("/api/rooms", "/api/rooms",
                                "get", "GET")
        == TC_ROUTE_METHOD_NOT_ALLOWED);
  CHECK(tc_security_route_check("/api/rooms", "/api/rooms",
                                NULL, "GET")
        == TC_ROUTE_METHOD_NOT_ALLOWED);
  CHECK(tc_security_route_check("/api/rooms?room=x", "/api/rooms",
                                "DELETE", "GET")
        == TC_ROUTE_METHOD_NOT_ALLOWED);

  if (fails) { printf("security-route-guard FAIL %d\n", fails); return 1; }
  printf("security-route-guard-ok\n");
  return 0;
}
