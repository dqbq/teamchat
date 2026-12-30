/* Unit guard for src/security/header_fold (security-03):
   obs-fold continuation lines (SP/HTAB at a header-line start)
   are present; SP/HTAB inside a value, the request line, and
   the body are not this guard's business. */
#include <stdio.h>
#include <string.h>
#include "../src/security/header_fold.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want) {
  int got = tc_security_header_fold_present(buf, len);
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}
static void checks(const char *label, const char *buf, int want) {
  check(label, buf, strlen(buf), want);
}

int main(void) {
  static const char body_fold[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 9\r\n\r\n folded!\n";

  checks("clean crlf", "GET / HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  checks("clean lf", "GET / HTTP/1.1\nHost: x\n\n", 0);
  checks("empty", "", 0);
  check("null empty", NULL, 0, 0);
  check("null with len is unverifiable", NULL, 5, 1);
  checks("no headers", "GET / HTTP/1.1\r\n\r\n", 0);
  checks("space in value is legal",
         "GET / HTTP/1.1\r\nX-A: a b c\r\n\r\n", 0);
  checks("tab in value is legal",
         "GET / HTTP/1.1\r\nX-A:\ta\tb\r\n\r\n", 0);
  check("body line starting with space not scanned", body_fold,
        sizeof body_fold - 1, 0);
  checks("sp continuation",
         "POST / HTTP/1.1\r\nX-A: 1\r\n 2\r\n\r\n", 1);
  checks("htab continuation",
         "POST / HTTP/1.1\r\nX-A: 1\r\n\t2\r\n\r\n", 1);
  checks("folded content-length tail",
         "POST / HTTP/1.1\r\nContent-Length: 5\r\n 5\r\n\r\n", 1);
  checks("first header line folded",
         "GET / HTTP/1.1\r\n Host: x\r\n\r\n", 1);
  checks("whitespace-only header line",
         "GET / HTTP/1.1\r\nHost: x\r\n \r\n\r\n", 1);
  checks("fold with lf endings",
         "GET / HTTP/1.1\nHost: x\n folded\n\n", 1);
  checks("fold with no terminator still bad",
         "GET / HTTP/1.1\r\nHost: x\r\n folded", 1);
  checks("later header still scanned",
         "GET / HTTP/1.1\r\nHost: x\r\nAccept: */*\r\n"
         "\tX-B: 2\r\n\r\n", 1);
  if (fails) {
    printf("security-header-fold: %d failures\n", fails);
    return 1;
  }
  printf("security-header-fold-ok\n");
  return 0;
}
