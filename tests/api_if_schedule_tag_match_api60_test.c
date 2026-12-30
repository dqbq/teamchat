/* api-60 unit guard: declared
   If-Schedule-Tag-Match (live
   shape in tests/
   api60_if_schedule_tag_match.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/if_schedule_tag_match_api60.h"
static int bad(const char *req) {
  return tc_api_if_schedule_tag_match_bad_api60(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: 12ab34\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \"\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \"12ab34\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \"12ab34\" junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \"a\" \"b\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Matchs: \"12ab34\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-If-Schedule-Tag-Match: \"12ab34\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: T\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \"12ab34-cd56ef\"\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nif-schedule-tag-match:\t \"12ab34\" \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \"a b\"\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \"a\\\"b\"\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: junk\r\nIf-Schedule-Tag-Match: \"12ab34\"\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nIf-Schedule-Tag-Match: \"12ab34\"\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nIf-Schedule-Tag-Match: \"12ab34\"\r\n") == 0);
  assert(tc_api_if_schedule_tag_match_bad_api60(NULL, 3) == 1);
  assert(tc_api_if_schedule_tag_match_bad_api60(NULL, 0) == 0);
  assert(tc_api_if_schedule_tag_match_bad_api60("", 0) == 0);
  printf("api-if-schedule-tag-match-ok\n");
  return 0;
}
