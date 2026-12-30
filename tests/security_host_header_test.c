/* Unit guard for src/security/host_header (security-08):
   HTTP/1.1 requires exactly one Host with a non-empty,
   whitespace-free value; HTTP/1.0 may omit it but a
   duplicate or empty Host is refused on either version.
   The body is never scanned and a non-1.0/1.1 version is
   request_line's verdict, not this guard's. */
#include <stdio.h>
#include <string.h>
#include "../src/security/host_header.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want) {
  int got = tc_security_host_header_bad(buf, len);
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}
static void checks(const char *label, const char *buf, int want) {
  check(label, buf, strlen(buf), want);
}

int main(void) {
  static const char body_host[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 9\r\n\r\nHost: y\r\n";
  static const char body_only_host[] =
      "POST /api/post HTTP/1.1\r\n"
      "Content-Length: 9\r\n\r\nHost: y\r\n";

  checks("clean http11", "GET /api/rooms HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("host with port", "GET / HTTP/1.1\r\n"
         "Host: example.ngrok-free.app:443\r\n\r\n", 0);
  checks("host case-insensitive name",
         "GET / HTTP/1.1\r\nHOST: x\r\n\r\n", 0);
  checks("host mixed case name",
         "GET / HTTP/1.1\r\nhOsT: x\r\n\r\n", 0);
  checks("no space after colon",
         "GET / HTTP/1.1\r\nHost:x\r\n\r\n", 0);
  checks("tab after colon",
         "GET / HTTP/1.1\r\nHost:\tx\t\r\n\r\n", 0);
  checks("lf endings", "GET / HTTP/1.1\nHost: x\n\n", 0);
  checks("host not first header",
         "GET / HTTP/1.1\r\nAccept: */*\r\nHost: x\r\n\r\n", 0);
  checks("http10 without host",
         "GET / HTTP/1.0\r\n\r\n", 0);
  checks("http10 with host",
         "GET / HTTP/1.0\r\nHost: x\r\n\r\n", 0);
  checks("garbage version is request_line verdict",
         "GET / GARBAGE\r\n\r\n", 0);
  checks("future version is request_line verdict",
         "GET / HTTP/9.9\r\n\r\n", 0);
  check("host line in body not a duplicate",
        body_host, sizeof body_host - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("http11 missing host",
         "GET /api/rooms HTTP/1.1\r\n\r\n", 1);
  checks("http11 other headers no host",
         "GET / HTTP/1.1\r\nAccept: */*\r\n\r\n", 1);
  checks("x-host does not satisfy",
         "GET / HTTP/1.1\r\nX-Host: x\r\n\r\n", 1);
  checks("hostname does not satisfy",
         "GET / HTTP/1.1\r\nHostname: x\r\n\r\n", 1);
  check("host only in body does not satisfy",
        body_only_host, sizeof body_only_host - 1, 1);
  checks("duplicate identical host",
         "GET / HTTP/1.1\r\nHost: x\r\nHost: x\r\n\r\n", 1);
  checks("duplicate differing host",
         "GET / HTTP/1.1\r\nHost: x\r\nHost: y\r\n\r\n", 1);
  checks("duplicate host http10",
         "GET / HTTP/1.0\r\nHost: x\r\nhost: y\r\n\r\n", 1);
  checks("empty host", "GET / HTTP/1.1\r\nHost:\r\n\r\n", 1);
  checks("spaces-only host",
         "GET / HTTP/1.1\r\nHost:   \r\n\r\n", 1);
  checks("tab-only host http10",
         "GET / HTTP/1.0\r\nHost:\t\r\n\r\n", 1);
  checks("space inside host value",
         "GET / HTTP/1.1\r\nHost: a b\r\n\r\n", 1);
  checks("tab inside host value",
         "GET / HTTP/1.1\r\nHost: a\tb\r\n\r\n", 1);
  check("null with len is unverifiable", NULL, 5, 1);
  if (fails) {
    printf("security-host-header: %d failure(s)\n", fails);
    return 1;
  }
  printf("security-host-header-ok\n");
  return 0;
}
