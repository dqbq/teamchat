/* Unit guard for
   src/security/set_cookie_security33
   (security-33): absent is the only legal
   Set-Cookie shape on this fetch-only
   POST; attributed, empty, duplicate,
   case variants and junk values are bad,
   Cookie is not judged, the name inside
   another field's value is inert, and
   the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/set_cookie_security33.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security33_set_cookie_bad(buf, len);
  if (got != want) {
    printf("FAIL %s: bad %d want %d\n", label, got,
           want);
    fails++;
  }
}
static void checks(const char *label, const char *buf,
                   int want) {
  check(label, buf, strlen(buf), want);
}
#define HEAD "POST /api/post HTTP/1.1\r\nHost: x\r\n"
#define TAIL "\r\n"

int main(void) {
  static const char body_bad[] =
      HEAD "Content-Length: 18\r\n\r\n"
      "Set-Cookie: sid=planted";
  checks("absent", HEAD TAIL, 0);
  checks("cookie is not the field",
         HEAD "Cookie: sid=abc\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: Set-Cookie: x\r\n" TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "Set-Cookie-X: x\r\n" TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("plain pair",
         HEAD "Set-Cookie: sid=planted\r\n" TAIL, 1);
  checks("attributed pair",
         HEAD "Set-Cookie: sid=planted; Path=/; "
         "HttpOnly\r\n" TAIL, 1);
  checks("case-insensitive name",
         HEAD "SET-COOKIE: sid=planted\r\n" TAIL, 1);
  checks("bare token value",
         HEAD "Set-Cookie: x\r\n" TAIL, 1);
  checks("empty value",
         HEAD "Set-Cookie:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Set-Cookie:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "Set-Cookie: a=1\r\n"
         "Set-Cookie: b=2\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "Set-Cookie: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Set-Cookie: sid=planted\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-set-cookie FAIL %d\n", fails);
    return 1;
  }
  printf("security-set-cookie-ok\n");
  return 0;
}
