/* Unit guard for src/security/request_line (security-07):
   the first line must be exactly METHOD SP TARGET SP
   HTTP/1.0|HTTP/1.1; a garbage/missing/future version, an
   extra token, doubled or HTAB separators are bad, while
   method/target bytes, header lines and the body are not
   this guard's business (route_guard keeps 404/405). */
#include <stdio.h>
#include <string.h>
#include "../src/security/request_line.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want) {
  int got = tc_security_request_line_bad(buf, len);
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
      "Content-Length: 11\r\n\r\nGET / GARBAGE";
  static const char ctrl_target[] =
      "GET /api/ro\x01oms HTTP/1.1\r\nHost: x\r\n\r\n";

  checks("clean http11 crlf",
         "GET /api/rooms HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  checks("clean http10 crlf",
         "GET /api/rooms HTTP/1.0\r\nHost: x\r\n\r\n", 0);
  checks("clean lf endings",
         "GET /api/rooms HTTP/1.1\nHost: x\n\n", 0);
  checks("query target", "GET /api/messages?room=lab&since=3 "
         "HTTP/1.1\r\n\r\n", 0);
  checks("post shape", "POST /api/post HTTP/1.1\r\n\r\n", 0);
  checks("wrong method is route_guard verdict",
         "DELETE /api/rooms HTTP/1.1\r\n\r\n", 0);
  checks("lowercase method is route_guard verdict",
         "get /api/rooms HTTP/1.1\r\n\r\n", 0);
  checks("oversized method shape still ok",
         "GETXXXXXXXXXXXXXXXXXXXX /api/rooms HTTP/1.1\r\n\r\n", 0);
  checks("absolute-form target shape ok",
         "GET http://x/api/rooms HTTP/1.1\r\n\r\n", 0);
  checks("asterisk target shape ok",
         "OPTIONS * HTTP/1.1\r\n\r\n", 0);
  check("control-byte target is route_guard verdict",
        ctrl_target, sizeof ctrl_target - 1, 0);
  check("bad shape in body not scanned", body_bad,
        sizeof body_bad - 1, 0);
  checks("header lines not scanned",
         "GET / HTTP/1.1\r\nGarbage Line Here\r\n\r\n", 0);

  checks("garbage version", "GET /api/rooms GARBAGE\r\n\r\n", 1);
  checks("missing version", "GET /api/rooms\r\n\r\n", 1);
  checks("future version", "GET /api/rooms HTTP/9.9\r\n\r\n", 1);
  checks("http2 version", "GET /api/rooms HTTP/2\r\n\r\n", 1);
  checks("lowercase version", "GET /api/rooms http/1.1\r\n\r\n", 1);
  checks("version with suffix",
         "GET /api/rooms HTTP/1.1x\r\n\r\n", 1);
  checks("extra fourth token",
         "GET /api/rooms HTTP/1.1 JUNK\r\n\r\n", 1);
  checks("double sp before target",
         "GET  /api/rooms HTTP/1.1\r\n\r\n", 1);
  checks("double sp before version",
         "GET /api/rooms  HTTP/1.1\r\n\r\n", 1);
  checks("trailing sp", "GET /api/rooms HTTP/1.1 \r\n\r\n", 1);
  checks("leading sp", " GET /api/rooms HTTP/1.1\r\n\r\n", 1);
  checks("tab separator after method",
         "GET\t/api/rooms HTTP/1.1\r\n\r\n", 1);
  checks("tab separator before version",
         "GET /api/rooms\tHTTP/1.1\r\n\r\n", 1);
  checks("empty first line", "\r\nGET / HTTP/1.1\r\n\r\n", 1);
  checks("method only", "GET\r\n\r\n", 1);
  checks("no line ending at all", "GET /api/rooms HTTP/1.1", 1);
  checks("empty buffer", "", 1);
  check("null empty", NULL, 0, 1);
  check("null with len is unverifiable", NULL, 5, 1);
  if (fails) {
    printf("security-request-line: %d failure(s)\n", fails);
    return 1;
  }
  printf("security-request-line-ok\n");
  return 0;
}
