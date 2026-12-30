/* api-09: Allow header line formatting, fail-closed. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/allow_header.h"

static void ok(const char *method, const char *want){
  char buf[64];
  memset(buf, 'x', sizeof buf);
  assert(tc_api_allow_header(method, buf, sizeof buf) == 1);
  assert(strcmp(buf, want) == 0);
}
static void bad(const char *method){
  char buf[64];
  memset(buf, 'x', sizeof buf);
  assert(tc_api_allow_header(method, buf, sizeof buf) == 0);
  assert(buf[0] == 0);
}
int main(void){
  /* The two methods this server allows, exact line bytes. */
  ok("GET", "Allow: GET\r\n");
  ok("POST", "Allow: POST\r\n");
  /* A valid token is formatted as given; the route table in
     the entry point is what limits values to GET/POST. */
  ok("get", "Allow: get\r\n");
  ok("M-SEARCH", "Allow: M-SEARCH\r\n");
  ok("1234567890123456", "Allow: 1234567890123456\r\n");
  /* Fail closed: nothing that could inject or split a header,
     and no over-long method, ever reaches the wire. */
  bad(NULL);
  bad("");
  bad("GE T");
  bad("GET:");
  bad("GET\r\nX-Injected: 1");
  bad("GET\n");
  bad("G\x7fT");
  bad("12345678901234567");
  /* Buffer discipline: exact fit works, one byte short or no
     buffer at all writes no truncated line. */
  {
    char exact[13]; /* "Allow: GET\r\n" + NUL */
    assert(tc_api_allow_header("GET", exact, sizeof exact) == 1);
    assert(strcmp(exact, "Allow: GET\r\n") == 0);
    char short_buf[12];
    memset(short_buf, 'x', sizeof short_buf);
    assert(tc_api_allow_header("GET", short_buf,
                               sizeof short_buf) == 0);
    assert(short_buf[0] == 0);
    assert(tc_api_allow_header("GET", NULL, 64) == 0);
    assert(tc_api_allow_header("GET", exact, 0) == 0);
  }
  printf("api-allow-header-ok\n");
  return 0;
}
