/* Unit guard for src/security/origin_guard (security-10):
   a POST Origin must be absent (non-browser client) or
   exactly one serialized origin whose authority equals
   the request Host; empty, "null", duplicate, malformed
   or cross-site origins are bad, and the body is never
   scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/origin_guard.h"

static int fails;
static void check(const char *label, const char *buf, size_t len,
                  int want_bad) {
  int bad = tc_security_origin_bad(buf, len);
  if (bad != want_bad) {
    printf("FAIL %s: bad %d want %d\n", label, bad, want_bad);
    fails++;
  }
}
static void checks(const char *label, const char *buf,
                   int want_bad) {
  check(label, buf, strlen(buf), want_bad);
}

int main(void) {
  static const char body_origin[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 24\r\n\r\nOrigin: http://evil\r\n";

  checks("absent origin", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("same origin http", "POST /api/post HTTP/1.1\r\n"
         "Host: chat.example\r\n"
         "Origin: http://chat.example\r\n\r\n", 0);
  checks("same origin https with port",
         "POST /api/post HTTP/1.1\r\n"
         "Host: chat.example:8443\r\n"
         "Origin: https://chat.example:8443\r\n\r\n", 0);
  checks("name and host case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: Chat.Example\r\n"
         "ORIGIN: http://CHAT.example\r\n\r\n", 0);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Origin:http://x\r\n\r\n", 0);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Origin:\thttp://x \t\r\n\r\n", 0);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nOrigin: http://x\n\n", 0);
  checks("default http port on host only",
         "POST /api/post HTTP/1.1\r\nHost: x:80\r\n"
         "Origin: http://x\r\n\r\n", 0);
  checks("default https port on origin only",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Origin: https://x:443\r\n\r\n", 0);
  checks("trailing dot host", "POST /api/post HTTP/1.1\r\n"
         "Host: x.\r\nOrigin: http://x\r\n\r\n", 0);
  checks("trailing dot with port",
         "POST /api/post HTTP/1.1\r\nHost: x:8080\r\n"
         "Origin: http://x.:8080\r\n\r\n", 0);
  checks("ipv6 same authority",
         "POST /api/post HTTP/1.1\r\nHost: [::1]:8080\r\n"
         "Origin: http://[::1]:8080\r\n\r\n", 0);
  checks("x-origin is not origin",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Origin: http://evil\r\n\r\n", 0);
  check("origin line in body inert", body_origin,
        sizeof body_origin - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("cross-site origin", "POST /api/post HTTP/1.1\r\n"
         "Host: chat.example\r\n"
         "Origin: http://evil.example\r\n\r\n", 1);
  checks("subdomain origin", "POST /api/post HTTP/1.1\r\n"
         "Host: chat.example\r\n"
         "Origin: http://sub.chat.example\r\n\r\n", 1);
  checks("suffix host trick", "POST /api/post HTTP/1.1\r\n"
         "Host: chat.example\r\n"
         "Origin: http://chat.example.evil\r\n\r\n", 1);
  checks("wrong port", "POST /api/post HTTP/1.1\r\n"
         "Host: x:8080\r\nOrigin: http://x:9090\r\n\r\n", 1);
  checks("missing port", "POST /api/post HTTP/1.1\r\n"
         "Host: x:8080\r\nOrigin: http://x\r\n\r\n", 1);
  checks("null origin", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: null\r\n\r\n", 1);
  checks("empty origin", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin:\r\n\r\n", 1);
  checks("blank origin", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin:   \r\n\r\n", 1);
  checks("duplicate identical", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: http://x\r\n"
         "Origin: http://x\r\n\r\n", 1);
  checks("duplicate differing", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: http://x\r\n"
         "Origin: http://evil\r\n\r\n", 1);
  checks("no scheme", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: x\r\n\r\n", 1);
  checks("other scheme", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: ftp://x\r\n\r\n", 1);
  checks("path after authority", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: http://x/api/post\r\n\r\n", 1);
  checks("trailing slash", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: http://x/\r\n\r\n", 1);
  checks("userinfo trick", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: http://x@evil\r\n\r\n", 1);
  checks("query after authority", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: http://x?y\r\n\r\n", 1);
  checks("non-digit port", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nOrigin: http://x:http\r\n\r\n", 1);
  checks("origin without host", "POST /api/post HTTP/1.1\r\n"
         "Origin: http://x\r\n\r\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-origin-guard FAIL %d\n", fails);
    return 1;
  }
  printf("security-origin-guard-ok\n");
  return 0;
}
