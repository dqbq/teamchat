/* Unit guard for src/security/fetch_user_security21
   (security-21/22): absent is the only legal
   Sec-Fetch-User shape on this fetch-only POST;
   "?1" (navigation-only), "?0", "1", "true",
   empty value, duplicate, list, parameterised
   or unknown values are bad, the token inside
   another field's value is inert, and the body
   is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/fetch_user_security21.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security21_fetch_user_bad(buf, len);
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
      "Content-Length: 22\r\n\r\nSec-Fetch-User: ?0";
  checks("absent", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("user activated navigation", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-User: ?1\r\n\r\n", 1);
  checks("name case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "SEC-FETCH-USER: ?1\r\n\r\n", 1);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-User:?1\r\n\r\n", 1);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-User:\t?1 \t\r\n\r\n", 1);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nSec-Fetch-User: ?1\n\n", 1);
  checks("token in another value is inert",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Note: ?0\r\n\r\n", 0);
  checks("x-sec-fetch-user is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Sec-Fetch-User: ?0\r\n\r\n", 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("not activated", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-User: ?0\r\n\r\n", 1);
  checks("bare one", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-User: 1\r\n\r\n", 1);
  checks("true word", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-User: true\r\n\r\n", 1);
  checks("empty value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-User:\r\n\r\n", 1);
  checks("blank value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-User:   \r\n\r\n", 1);
  checks("duplicate identical",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-User: ?1\r\n"
         "Sec-Fetch-User: ?1\r\n\r\n", 1);
  checks("duplicate differing",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-User: ?1\r\n"
         "Sec-Fetch-User: ?0\r\n\r\n", 1);
  checks("comma list", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-User: ?1, ?1\r\n\r\n", 1);
  checks("parameterised", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-User: ?1;x=1\r\n\r\n", 1);
  checks("prefixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-User: x?1\r\n\r\n", 1);
  checks("suffixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-User: ?1x\r\n\r\n", 1);
  checks("unknown token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-User: banana\r\n\r\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-fetch-user FAIL %d\n", fails);
    return 1;
  }
  printf("security-fetch-user-ok\n");
  return 0;
}
