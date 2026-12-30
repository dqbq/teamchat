/* api-10: Date header line formatting, fail-closed. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/date_header.h"

static void ok(long long epoch, const char *want){
  char buf[64];
  memset(buf, 'x', sizeof buf);
  assert(tc_api_date_header(epoch, buf, sizeof buf) == 1);
  assert(strcmp(buf, want) == 0);
}
static void bad(long long epoch){
  char buf[64];
  memset(buf, 'x', sizeof buf);
  assert(tc_api_date_header(epoch, buf, sizeof buf) == 0);
  assert(buf[0] == 0);
}
int main(void){
  /* Epoch, a leap day, the RFC 9110 example instant, a
     century non-leap year start, and the last representable
     second: exact IMF-fixdate line bytes. */
  ok(0, "Date: Thu, 01 Jan 1970 00:00:00 GMT\r\n");
  ok(951782400LL, "Date: Tue, 29 Feb 2000 00:00:00 GMT\r\n");
  ok(1445412480LL, "Date: Wed, 21 Oct 2015 07:28:00 GMT\r\n");
  ok(4102444800LL, "Date: Fri, 01 Jan 2100 00:00:00 GMT\r\n");
  ok(253402300799LL,
     "Date: Fri, 31 Dec 9999 23:59:59 GMT\r\n");
  /* Fail closed: before the epoch or past a four-digit year
     is never a guessed or wrapped date. */
  bad(-1);
  bad(253402300800LL);
  /* Buffer discipline: exact fit works, one byte short or no
     buffer at all writes no truncated line. */
  {
    char exact[38]; /* 37-byte line + NUL */
    assert(tc_api_date_header(0, exact, sizeof exact) == 1);
    assert(strcmp(exact,
      "Date: Thu, 01 Jan 1970 00:00:00 GMT\r\n") == 0);
    char short_buf[37];
    memset(short_buf, 'x', sizeof short_buf);
    assert(tc_api_date_header(0, short_buf,
                              sizeof short_buf) == 0);
    assert(short_buf[0] == 0);
    assert(tc_api_date_header(0, NULL, 64) == 0);
    assert(tc_api_date_header(0, exact, 0) == 0);
  }
  printf("api-date-header-ok\n");
  return 0;
}
