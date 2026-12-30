/* api-61 unit guard: declared
   Schedule-Tag (live
   shape in tests/
   api61_schedule_tag.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/schedule_tag_api61.h"
static int bad(const char *req) {
  return tc_api_schedule_tag_bad_api61(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: 12ab34\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: \"\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: \"12ab34\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: \"12ab34\" junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: \"a\" \"b\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tags: \"12ab34\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Schedule-Tag: \"12ab34\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nIf-Schedule-Tag-Match: \"12ab34\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: \"12ab34-cd56ef\"\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nschedule-tag:\t \"12ab34\" \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: \"a b\"\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: \"a\\\"b\"\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Tag: junk\r\nSchedule-Tag: \"12ab34\"\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nSchedule-Tag: \"12ab34\"\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nSchedule-Tag: \"12ab34\"\r\n") == 0);
  assert(tc_api_schedule_tag_bad_api61(NULL, 3) == 1);
  assert(tc_api_schedule_tag_bad_api61(NULL, 0) == 0);
  assert(tc_api_schedule_tag_bad_api61("", 0) == 0);
  printf("api-schedule-tag-ok\n");
  return 0;
}
