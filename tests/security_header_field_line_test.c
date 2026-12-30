/* Unit guard for src/security/header_field_line (security-05):
   a non-empty header line with no colon, or with the colon at
   the line start (empty field name), is bad; a colon after a
   non-empty name, the request line, and the body are not this
   guard's business. */
#include <stdio.h>
#include <string.h>
#include "../src/security/header_field_line.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want) {
  int got = tc_security_header_field_line_bad(buf, len);
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}
static void checks(const char *label, const char *buf, int want) {
  check(label, buf, strlen(buf), want);
}

int main(void) {
  static const char body_junk[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 9\r\n\r\njunkline\r\n";

  checks("clean crlf", "GET / HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  checks("clean lf", "GET / HTTP/1.1\nHost: x\n\n", 0);
  checks("empty", "", 0);
  check("null empty", NULL, 0, 0);
  check("null with len is unverifiable", NULL, 5, 1);
  checks("no headers", "GET / HTTP/1.1\r\n\r\n", 0);
  checks("empty value is a field line",
         "GET / HTTP/1.1\r\nX-A:\r\n\r\n", 0);
  checks("colon inside value is legal",
         "GET / HTTP/1.1\r\nX-A: b : c\r\n\r\n", 0);
  checks("pad before colon is name-pad guard, not this one",
         "GET / HTTP/1.1\r\nX-A : 1\r\n\r\n", 0);
  checks("folded line with colon is fold guard, not this one",
         "GET / HTTP/1.1\r\nX-A: 1\r\n folded: 2\r\n\r\n", 0);
  check("junk line in body not scanned", body_junk,
        sizeof body_junk - 1, 0);
  checks("junk line no colon",
         "GET / HTTP/1.1\r\nHost: x\r\njunkline\r\n\r\n", 1);
  checks("junk line with spaces no colon",
         "POST / HTTP/1.1\r\nContent-Length: 5\r\n"
         "GET /api/rooms HTTP/1.1\r\n\r\n", 1);
  checks("empty field name",
         "GET / HTTP/1.1\r\n: x\r\n\r\n", 1);
  checks("empty field name later header",
         "GET / HTTP/1.1\r\nHost: x\r\n: x\r\n\r\n", 1);
  checks("junk line with lf endings",
         "GET / HTTP/1.1\nHost: x\njunk\n\n", 1);
  checks("junk line with no terminator still bad",
         "GET / HTTP/1.1\r\nHost: x\r\njunk", 1);
  checks("later junk header still scanned",
         "GET / HTTP/1.1\r\nHost: x\r\nAccept: */*\r\n"
         "junk\r\n\r\n", 1);
  if (fails) {
    printf("security-header-field-line: %d failures\n", fails);
    return 1;
  }
  printf("security-header-field-line-ok\n");
  return 0;
}
