/* api-62 unit guard: declared
   CalDAV-Timezones (live
   shape in tests/
   api62_caldav_timezones.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/caldav_timezones_api62.h"
static int bad(const char *req) {
  return tc_api_caldav_timezones_bad_api62(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: true\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: false\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: 1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: TT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: \"T\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: T junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezone: T\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-CalDAV-Timezones: F\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezoness: T\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: T\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\ncaldav-timezones:\t F \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: t\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: f\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nCalDAV-Timezones: junk\r\nCalDAV-Timezones: F\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nCalDAV-Timezones: T\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nCalDAV-Timezones: T\r\n") == 0);
  assert(tc_api_caldav_timezones_bad_api62(NULL, 3) == 1);
  assert(tc_api_caldav_timezones_bad_api62(NULL, 0) == 0);
  assert(tc_api_caldav_timezones_bad_api62("", 0) == 0);
  printf("api-caldav-timezones-ok\n");
  return 0;
}
