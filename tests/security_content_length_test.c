/* Unit guard for src/security/content_length (security-02):
   strict digits, identical duplicates ok, differing duplicates
   and any junk invalid (-2), absent -1, saturation above cap. */
#include <stdio.h>
#include <string.h>
#include "../src/security/content_length.h"

static int fails;
static void check(const char *label, const char *headers, long want) {
  long got = tc_security_content_length(headers, strlen(headers));
  if (got != want) {
    printf("FAIL %s: got %ld want %ld\n", label, got, want);
    fails++;
  }
}

int main(void) {
  check("absent", "GET / HTTP/1.1\r\nHost: x\r\n\r\n", -1);
  check("null-ish empty", "", -1);
  check("simple", "POST /api/post HTTP/1.1\r\nContent-Length: 42\r\n\r\n", 42);
  check("zero", "POST / HTTP/1.1\ncontent-length:0\n\n", 0);
  check("case-insensitive",
        "POST / HTTP/1.1\r\nCONTENT-LENGTH: 7\r\n\r\n", 7);
  check("padding and leading zeros",
        "POST / HTTP/1.1\r\nContent-Length:\t 00042 \t\r\n\r\n", 42);
  check("identical duplicate",
        "POST / HTTP/1.1\r\nContent-Length: 5\r\n"
        "Content-Length: 005\r\n\r\n", 5);
  check("differing duplicate",
        "POST / HTTP/1.1\r\nContent-Length: 5\r\n"
        "Content-Length: 6\r\n\r\n", -2);
  check("trailing junk",
        "POST / HTTP/1.1\r\nContent-Length: 5abc\r\n\r\n", -2);
  check("comma list is junk here",
        "POST / HTTP/1.1\r\nContent-Length: 5, 5\r\n\r\n", -2);
  check("negative", "POST / HTTP/1.1\r\nContent-Length: -5\r\n\r\n", -2);
  check("plus sign", "POST / HTTP/1.1\r\nContent-Length: +5\r\n\r\n", -2);
  check("empty value", "POST / HTTP/1.1\r\nContent-Length:\r\n\r\n", -2);
  check("blank value", "POST / HTTP/1.1\r\nContent-Length:  \r\n\r\n", -2);
  check("inner space", "POST / HTTP/1.1\r\nContent-Length: 4 2\r\n\r\n", -2);
  check("saturates above cap",
        "POST / HTTP/1.1\r\nContent-Length: 99999999999999999999\r\n\r\n",
        TC_SECURITY_CL_SATURATED);
  check("junk after huge digits still invalid",
        "POST / HTTP/1.1\r\nContent-Length: 99999999999999999999x\r\n\r\n",
        -2);
  check("name in another value is not a header",
        "POST / HTTP/1.1\r\nX-Note: Content-Length: 5\r\n\r\n", -1);
  check("space before colon is not a header",
        "POST / HTTP/1.1\r\nContent-Length : 5\r\n\r\n", -1);
  check("request line is not a header",
        "Content-Length: 5\r\nHost: x\r\n\r\n", -1);
  check("later headers still scanned",
        "POST / HTTP/1.1\r\nHost: x\r\nAccept: */*\r\n"
        "Content-Length: 9\r\n\r\n", 9);
  if (fails) {
    printf("security-content-length: %d failures\n", fails);
    return 1;
  }
  printf("security-content-length-ok\n");
  return 0;
}
