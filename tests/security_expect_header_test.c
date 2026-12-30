/* Unit guard for src/security/expect_header (security-09):
   exactly one "Expect: 100-continue" is the only legal
   expectation and the only continue trigger; empty,
   duplicate, list, parameterised or unknown expectations
   are bad, the token inside another field's value is
   inert, and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/expect_header.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want_bad, int want_continue) {
  int bad = tc_security_expect_header_bad(buf, len);
  int cont = tc_security_expect_continue(buf, len);
  if (bad != want_bad || cont != want_continue) {
    printf("FAIL %s: bad %d want %d, continue %d want %d\n",
           label, bad, want_bad, cont, want_continue);
    fails++;
  }
}
static void checks(const char *label, const char *buf,
                   int want_bad, int want_continue) {
  check(label, buf, strlen(buf), want_bad, want_continue);
}

int main(void) {
  static const char body_expect[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 22\r\n\r\nExpect: banana\r\n";
  static const char body_continue[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 25\r\n\r\nExpect: 100-continue\r\n";

  checks("absent", "GET /api/rooms HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0, 0);
  checks("legal continue", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nExpect: 100-continue\r\n"
         "Content-Length: 3\r\n\r\n", 0, 1);
  checks("name and value case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "EXPECT: 100-Continue\r\n\r\n", 0, 1);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect:100-continue\r\n\r\n", 0, 1);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect:\t100-continue \t\r\n\r\n", 0, 1);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nExpect: 100-continue\n\n", 0, 1);
  checks("token in another value is inert",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Note: 100-continue\r\n\r\n", 0, 0);
  checks("x-expect is not expect",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Expect: banana\r\n\r\n", 0, 0);
  check("expect line in body inert", body_expect,
        sizeof body_expect - 1, 0, 0);
  check("continue line in body inert", body_continue,
        sizeof body_continue - 1, 0, 0);
  checks("empty buffer", "", 0, 0);
  check("null empty", NULL, 0, 0, 0);

  checks("unknown expectation",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect: banana\r\n\r\n", 1, 0);
  checks("empty expectation",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect:\r\n\r\n", 1, 0);
  checks("blank expectation",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect:   \r\n\r\n", 1, 0);
  checks("duplicate identical",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect: 100-continue\r\n"
         "Expect: 100-continue\r\n\r\n", 1, 0);
  checks("duplicate differing",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect: 100-continue\r\nExpect: banana\r\n\r\n",
         1, 0);
  checks("comma list",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect: 100-continue, banana\r\n\r\n", 1, 0);
  checks("parameterised",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect: 100-continue;x=1\r\n\r\n", 1, 0);
  checks("prefixed token",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect: x100-continue\r\n\r\n", 1, 0);
  checks("suffixed token",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect: 100-continuex\r\n\r\n", 1, 0);
  checks("spaced token",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Expect: 100- continue\r\n\r\n", 1, 0);
  check("null with length", NULL, 5, 1, 0);

  if (fails) {
    printf("security-expect-header FAIL %d\n", fails);
    return 1;
  }
  printf("security-expect-header-ok\n");
  return 0;
}
