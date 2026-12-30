/* api-25 unit guard: declared Cache-Control
   only-if-cached judged against the no-store
   origin (live shape in
   tests/api25_cache_control.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/cache_control_api25.h"

static int bad(const char *req) {
  return tc_api_cache_control_only_if_cached_api25(
      req, strlen(req));
}

int main(void) {
  /* Absent field proceeds, either line ending. */
  assert(bad("GET /api/rooms HTTP/1.1\r\n"
             "Host: x\r\n\r\n") == 0);
  assert(bad("POST /api/post HTTP/1.1\n"
             "Host: x\n\n") == 0);
  /* An empty field declares nothing. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: , ,\r\n\r\n") == 0);
  /* Directives the fresh no-store response
     already honours proceed, any field case,
     OWS around separators. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: no-cache\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "cache-control:\t max-age=0 , no-store "
             "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: max-stale=60, "
             "min-fresh=5, no-transform\r\n"
             "\r\n") == 0);
  /* A quoted extension value is one element:
     the directive name as text, even after a
     quoted comma, does not forge it. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: x-ext=\"only-if-cached\""
             "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: x-ext=\"a, "
             "only-if-cached\"\r\n\r\n") == 0);
  /* Lookalike directive and field are inert. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: only-if-cached-please"
             "\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control-X: only-if-cached\r\n"
             "\r\n") == 0);
  /* only-if-cached is bad: alone, among
     others, any case, with an argument, and
     in a duplicate field combined. */
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: only-if-cached\r\n"
             "\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Cache-Control: no-cache, "
             "ONLY-IF-CACHED\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: only-if-cached=1\r\n"
             "\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\n"
             "Cache-Control: max-age=0\r\n"
             "Cache-Control: only-if-cached\r\n"
             "\r\n") == 1);
  /* A body line is inert. */
  assert(bad("POST /api/post HTTP/1.1\r\n"
             "Host: x\r\n\r\n"
             "Cache-Control: only-if-cached\r\n") == 0);
  /* NULL/empty contract. */
  assert(tc_api_cache_control_only_if_cached_api25(
             NULL, 3) == 1);
  assert(tc_api_cache_control_only_if_cached_api25(
             NULL, 0) == 0);
  assert(tc_api_cache_control_only_if_cached_api25(
             "", 0) == 0);
  printf("api-cache-control-ok\n");
  return 0;
}
