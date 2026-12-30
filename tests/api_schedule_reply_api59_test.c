/* api-59 unit guard: declared
   Schedule-Reply (live shape in
   tests/api59_schedule_reply.py). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/schedule_reply_api59.h"
static int bad(const char *req) {
  return tc_api_schedule_reply_bad_api59(
      req, strlen(req));
}
int main(void) {
  assert(bad("GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n") == 0);
  assert(bad("GET /api/rooms HTTP/1.1\nHost: x\n\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply:\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: \t \r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: true\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: yes\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: 1\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: TT\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: \"T\"\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: T junk\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: X\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Replys: T\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nX-Schedule-Reply: F\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nOrdering-Type: DAV:custom\r\n\r\n") == 0);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: T\r\n\r\n") == 1);
  assert(bad("GET /api/rooms HTTP/1.1\r\nschedule-reply:\t F \r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: t\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: f\r\n\r\n") == 1);
  assert(bad("GET / HTTP/1.1\r\nSchedule-Reply: junk\r\nSchedule-Reply: F\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nSchedule-Reply: F\r\n\r\n") == 1);
  assert(bad("POST /api/post HTTP/1.1\r\nHost: x\r\n\r\nSchedule-Reply: F\r\n") == 0);
  assert(tc_api_schedule_reply_bad_api59(NULL, 3) == 1);
  assert(tc_api_schedule_reply_bad_api59(NULL, 0) == 0);
  assert(tc_api_schedule_reply_bad_api59("", 0) == 0);
  printf("api-schedule-reply-ok\n");
  return 0;
}
