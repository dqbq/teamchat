/* Unit guard for src/security/body_framing (security-16):
   received bytes past the declared Content-Length, or any
   body bytes with no declared length, are bad; exact-length
   and shorter bodies, header-only requests and a missing
   header terminator are not this guard's verdict. */
#include <stdio.h>
#include <string.h>
#include "../src/security/body_framing.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  long content_length, int want) {
  int got = tc_security_body_framing_bad(buf, len, content_length);
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}
static void checks(const char *label, const char *buf,
                   long content_length, int want) {
  check(label, buf, strlen(buf), content_length, want);
}

int main(void) {
  static const char post[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 5\r\n\r\nx=1&y";
  static const char post_extra[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 5\r\n\r\nx=1&y&agent=you";
  static const char post_zero[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 0\r\n\r\nroom=lab&agent=you&body=x";
  static const char get_trail[] =
      "GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n"
      "GET /api/post HTTP/1.1\r\n";
  static const char lf_extra[] =
      "POST /api/post HTTP/1.1\nHost: x\n"
      "Content-Length: 3\n\nabcX";
  static const char embedded_nul[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 3\r\n\r\nab\0c";

  checks("exact length", post, 5, 0);
  checks("extra fields past length", post_extra, 5, 1);
  checks("zero length with body", post_zero, 0, 1);
  checks("zero length no body",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Content-Length: 0\r\n\r\n", 0, 0);
  checks("undeclared trailing bytes", get_trail, -1, 1);
  checks("no length header only",
         "GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n", -1, 0);
  checks("lf headers extra byte", lf_extra, 3, 1);
  checks("lf headers exact",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Content-Length: 3\n\nabc", 3, 0);
  check("embedded NUL counts as a byte", embedded_nul,
        sizeof embedded_nul - 1, 3, 1);
  checks("shorter than declared is incomplete, not framing",
         post, 99, 0);
  checks("no terminator, no boundary to judge",
         "GET / HTTP/1.1\r\nHost: x", -1, 0);
  checks("empty", "", -1, 0);
  check("null empty", NULL, 0, -1, 0);
  check("null with len is unverifiable", NULL, 5, -1, 1);
  if (fails) {
    printf("security-body-framing: %d failures\n", fails);
    return 1;
  }
  printf("security-body-framing-ok\n");
  return 0;
}
