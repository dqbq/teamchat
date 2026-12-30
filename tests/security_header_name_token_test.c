/* Unit guard for src/security/header_name_token (security-06):
   a field name that is empty or carries a non-tchar byte is
   bad; token names (every tchar class), value bytes, the
   request line, no-colon lines and the body are not this
   guard's business. */
#include <stdio.h>
#include <string.h>
#include "../src/security/header_name_token.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want) {
  int got = tc_security_header_name_token_bad(buf, len);
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}
static void checks(const char *label, const char *buf, int want) {
  check(label, buf, strlen(buf), want);
}

int main(void) {
  static const char body_bad[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 11\r\n\r\nBad Name: x";
  static const char obs_text_name[] =
      "GET / HTTP/1.1\r\nX-\xc3\xa9: 1\r\n\r\n";

  checks("clean crlf", "GET / HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  checks("clean lf", "GET / HTTP/1.1\nHost: x\n\n", 0);
  checks("empty", "", 0);
  check("null empty", NULL, 0, 0);
  check("null with len is unverifiable", NULL, 5, 1);
  checks("no headers", "GET / HTTP/1.1\r\n\r\n", 0);
  checks("every tchar class in name",
         "GET / HTTP/1.1\r\n"
         "Aa09!#$%&'*+-.^_`|~: 1\r\n\r\n", 0);
  checks("value bytes never judged",
         "GET / HTTP/1.1\r\nX-A: (a b) @ [x] {y}\r\n\r\n", 0);
  checks("empty value is fine",
         "GET / HTTP/1.1\r\nX-A:\r\n\r\n", 0);
  checks("no-colon line is field-line guard, not this one",
         "GET / HTTP/1.1\r\njunkline\r\n\r\n", 0);
  check("bad name in body not scanned", body_bad,
        sizeof body_bad - 1, 0);
  checks("space inside name",
         "GET / HTTP/1.1\r\nBad Name: x\r\n\r\n", 1);
  checks("at sign in name",
         "GET / HTTP/1.1\r\nX@Y: x\r\n\r\n", 1);
  checks("parens in name",
         "GET / HTTP/1.1\r\nX(Y): x\r\n\r\n", 1);
  checks("slash in name",
         "GET / HTTP/1.1\r\nX/Y: x\r\n\r\n", 1);
  checks("bracket in name",
         "GET / HTTP/1.1\r\nX[0]: x\r\n\r\n", 1);
  checks("quote in name",
         "GET / HTTP/1.1\r\nX\"Y: x\r\n\r\n", 1);
  checks("empty field name",
         "GET / HTTP/1.1\r\n: x\r\n\r\n", 1);
  check("obs-text byte in name", obs_text_name,
        sizeof obs_text_name - 1, 1);
  checks("bad name later header still scanned",
         "GET / HTTP/1.1\r\nHost: x\r\nAccept: */*\r\n"
         "Bad Name: x\r\n\r\n", 1);
  checks("bad name with lf endings",
         "GET / HTTP/1.1\nBad Name: x\n\n", 1);
  checks("bad name with no terminator still bad",
         "GET / HTTP/1.1\r\nBad Name: x", 1);
  if (fails) {
    printf("security-header-name-token: %d failures\n", fails);
    return 1;
  }
  printf("security-header-name-token-ok\n");
  return 0;
}
