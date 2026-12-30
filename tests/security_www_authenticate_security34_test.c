/* Unit guard for
   src/security/www_authenticate_security34
   (security-34): absent is the only legal
   WWW-Authenticate shape on this
   fetch-only POST; parameterised, empty,
   duplicate, case variants and junk
   values are bad, Authorization is not
   judged, the name inside another field's
   value is inert, and the body is never
   scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/www_authenticate_security34.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security34_www_authenticate_bad(buf, len);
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
      HEAD "Content-Length: 30\r\n\r\n"
      "WWW-Authenticate: Basic realm=\"x\"";
  checks("absent", HEAD TAIL, 0);
  checks("authorization is not the field",
         HEAD "Authorization: Basic abc\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: WWW-Authenticate: x\r\n" TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "WWW-Authenticate-X: x\r\n" TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("basic challenge",
         HEAD "WWW-Authenticate: Basic realm=\"x\"\r\n"
         TAIL, 1);
  checks("bearer challenge",
         HEAD "WWW-Authenticate: Bearer realm=\"x\", "
         "error=\"invalid_token\"\r\n" TAIL, 1);
  checks("case-insensitive name",
         HEAD "WWW-AUTHENTICATE: Basic\r\n" TAIL, 1);
  checks("bare scheme value",
         HEAD "WWW-Authenticate: Basic\r\n" TAIL, 1);
  checks("empty value",
         HEAD "WWW-Authenticate:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "WWW-Authenticate:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "WWW-Authenticate: Basic\r\n"
         "WWW-Authenticate: Bearer\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "WWW-Authenticate: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "WWW-Authenticate: Basic\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-www-authenticate FAIL %d\n", fails);
    return 1;
  }
  printf("security-www-authenticate-ok\n");
  return 0;
}
