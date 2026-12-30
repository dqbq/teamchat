/* Unit guard for src/security/header_name_pad (security-04):
   SP/HTAB immediately before a header line's first colon is
   present; pad after the colon, pad inside a value, the
   request line, and the body are not this guard's business. */
#include <stdio.h>
#include <string.h>
#include "../src/security/header_name_pad.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want) {
  int got = tc_security_header_name_pad_present(buf, len);
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}
static void checks(const char *label, const char *buf, int want) {
  check(label, buf, strlen(buf), want);
}

int main(void) {
  static const char body_pad[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 9\r\n\r\nX-A : 1\r\n";

  checks("clean crlf", "GET / HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  checks("clean lf", "GET / HTTP/1.1\nHost: x\n\n", 0);
  checks("empty", "", 0);
  check("null empty", NULL, 0, 0);
  check("null with len is unverifiable", NULL, 5, 1);
  checks("no headers", "GET / HTTP/1.1\r\n\r\n", 0);
  checks("pad after colon is legal",
         "GET / HTTP/1.1\r\nX-A:  a b\r\n\r\n", 0);
  checks("tab after colon is legal",
         "GET / HTTP/1.1\r\nX-A:\ta\r\n\r\n", 0);
  checks("colon inside value is legal",
         "GET / HTTP/1.1\r\nX-A: b : c\r\n\r\n", 0);
  checks("time-like value is legal",
         "GET / HTTP/1.1\r\nX-A: 07 : 03\r\n\r\n", 0);
  checks("no colon line is not this guard",
         "GET / HTTP/1.1\r\nX-A junk\r\n\r\n", 0);
  checks("colon at line start is not this guard",
         "GET / HTTP/1.1\r\n: x\r\n\r\n", 0);
  check("padded name in body not scanned", body_pad,
        sizeof body_pad - 1, 0);
  checks("space before colon",
         "POST / HTTP/1.1\r\nContent-Length : 5\r\n\r\n", 1);
  checks("tab before colon",
         "POST / HTTP/1.1\r\nContent-Length\t: 5\r\n\r\n", 1);
  checks("padded generic name",
         "GET / HTTP/1.1\r\nHost : x\r\n\r\n", 1);
  checks("padded name with lf endings",
         "GET / HTTP/1.1\nHost: x\nX-A : 1\n\n", 1);
  checks("padded name with no terminator still bad",
         "GET / HTTP/1.1\r\nHost: x\r\nX-A : 1", 1);
  checks("later header still scanned",
         "GET / HTTP/1.1\r\nHost: x\r\nAccept: */*\r\n"
         "X-B : 2\r\n\r\n", 1);
  if (fails) {
    printf("security-header-name-pad: %d failures\n", fails);
    return 1;
  }
  printf("security-header-name-pad-ok\n");
  return 0;
}
