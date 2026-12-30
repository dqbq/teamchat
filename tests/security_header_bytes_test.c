/* Unit guard for src/security/header_bytes (security-02):
   control bytes (NUL, VT/FF, DEL, bare CR) in header lines
   are bad; HTAB, CRLF, bare-LF line endings, high bytes, the
   request line, and the body are not this guard's business. */
#include <stdio.h>
#include <string.h>
#include "../src/security/header_bytes.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want) {
  int got = tc_security_header_bytes_bad(buf, len);
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}
static void checks(const char *label, const char *buf, int want) {
  check(label, buf, strlen(buf), want);
}

int main(void) {
  static const char nul_value[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\nX-A: a\0b\r\n\r\n";
  static const char nul_name[] =
      "GET / HTTP/1.1\r\nHo\0st: x\r\n\r\n";
  static const char body_control[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 3\r\n\r\n\0\1\2";

  checks("clean crlf", "GET / HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  checks("clean lf", "GET / HTTP/1.1\nHost: x\n\n", 0);
  checks("empty", "", 0);
  check("null empty", NULL, 0, 0);
  check("null with len is unverifiable", NULL, 5, 1);
  checks("no headers", "GET / HTTP/1.1\r\n\r\n", 0);
  checks("tab in value is legal",
         "GET / HTTP/1.1\r\nX-A:\ta\tb\r\n\r\n", 0);
  checks("high bytes are legal",
         "GET / HTTP/1.1\r\nX-A: caf\xc3\xa9\r\n\r\n", 0);
  checks("request line control is route_guard's",
         "GET /api/ro\x01oms HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  checks("request line del is route_guard's",
         "GET /api/rooms\x7f HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  check("body control bytes not scanned", body_control,
        sizeof body_control - 1, 0);
  check("nul in header value", nul_value, sizeof nul_value - 1, 1);
  check("nul in header name", nul_name, sizeof nul_name - 1, 1);
  checks("vt in value", "GET / HTTP/1.1\r\nX-A: a\x0b" "b\r\n\r\n", 1);
  checks("ff in value", "GET / HTTP/1.1\r\nX-A: a\x0c" "b\r\n\r\n", 1);
  checks("esc in value", "GET / HTTP/1.1\r\nX-A: a\x1b" "b\r\n\r\n", 1);
  checks("del in value", "GET / HTTP/1.1\r\nX-A: a\x7f" "b\r\n\r\n", 1);
  checks("bare cr splits a fake header",
         "POST / HTTP/1.1\r\nX-A: 1\rContent-Length: 5\r\n\r\n", 1);
  checks("trailing bare cr, no terminator",
         "GET / HTTP/1.1\r\nHost: x\r", 1);
  checks("control with no terminator still bad",
         "GET / HTTP/1.1\r\nX-A: \x01", 1);
  checks("later header still scanned",
         "GET / HTTP/1.1\r\nHost: x\r\nAccept: */*\r\n"
         "X-B: \x02\r\n\r\n", 1);
  if (fails) {
    printf("security-header-bytes: %d failures\n", fails);
    return 1;
  }
  printf("security-header-bytes-ok\n");
  return 0;
}
