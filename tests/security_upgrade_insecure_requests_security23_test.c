/* Unit guard for
   src/security/upgrade_insecure_requests_security23
   (security-23): absent is the only legal
   Upgrade-Insecure-Requests shape on this
   fetch-only POST; "1" (navigation-only),
   "0", "?1", "true", empty value, duplicate,
   list, parameterised or unknown values are
   bad, the token inside another field's value
   is inert, and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/upgrade_insecure_requests_security23.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got =
      tc_security23_upgrade_insecure_requests_bad(buf, len);
  if (got != want) {
    printf("FAIL %s: bad %d want %d\n", label, got, want);
    fails++;
  }
}
static void checks(const char *label, const char *buf,
                   int want) {
  check(label, buf, strlen(buf), want);
}

int main(void) {
  static const char body_bad[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 22\r\n\r\nUpgrade-Insecure-Requests: 0";
  checks("absent", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("navigation upgrade claim", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nUpgrade-Insecure-Requests: 1\r\n\r\n", 1);
  checks("name case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "UPGRADE-INSECURE-REQUESTS: 1\r\n\r\n", 1);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Upgrade-Insecure-Requests:1\r\n\r\n", 1);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Upgrade-Insecure-Requests:\t1 \t\r\n\r\n", 1);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nUpgrade-Insecure-Requests: 1\n\n", 1);
  checks("token in another value is inert",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Note: 0\r\n\r\n", 0);
  checks("x-upgrade-insecure-requests is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Upgrade-Insecure-Requests: 0\r\n\r\n", 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("zero claim", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nUpgrade-Insecure-Requests: 0\r\n\r\n", 1);
  checks("structured boolean", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nUpgrade-Insecure-Requests: ?1\r\n\r\n", 1);
  checks("true word", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nUpgrade-Insecure-Requests: true\r\n\r\n", 1);
  checks("empty value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nUpgrade-Insecure-Requests:\r\n\r\n", 1);
  checks("blank value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nUpgrade-Insecure-Requests:   \r\n\r\n", 1);
  checks("duplicate identical",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Upgrade-Insecure-Requests: 1\r\n"
         "Upgrade-Insecure-Requests: 1\r\n\r\n", 1);
  checks("duplicate differing",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Upgrade-Insecure-Requests: 1\r\n"
         "Upgrade-Insecure-Requests: 0\r\n\r\n", 1);
  checks("comma list", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Upgrade-Insecure-Requests: 1, 1\r\n\r\n", 1);
  checks("parameterised", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Upgrade-Insecure-Requests: 1;x=1\r\n\r\n", 1);
  checks("prefixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Upgrade-Insecure-Requests: x1\r\n\r\n", 1);
  checks("suffixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Upgrade-Insecure-Requests: 1x\r\n\r\n", 1);
  checks("unknown token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nUpgrade-Insecure-Requests: banana\r\n\r\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-upgrade-insecure-requests FAIL %d\n", fails);
    return 1;
  }
  printf("security-upgrade-insecure-requests-ok\n");
  return 0;
}
