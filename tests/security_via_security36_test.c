/* Unit guard for
   src/security/via_security36
   (security-36): absent is the only
   legal Via shape on this fetch-only
   POST; chain, empty, duplicate, case
   variants and junk values are bad,
   Proxy-Authorization and
   Proxy-Authenticate are not judged
   here, the name inside another
   field's value is inert, and the
   body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/via_security36.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security36_via_bad(buf, len);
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
      HEAD "Content-Length: 14\r\n\r\n"
      "Via: 1.1 forged";
  checks("absent", HEAD TAIL, 0);
  checks("proxy-authorization is not the field",
         HEAD "Proxy-Authorization: Basic abc\r\n"
         TAIL, 0);
  checks("proxy-authenticate is not the field",
         HEAD "Proxy-Authenticate: Basic\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: Via: 1.1 forged\r\n" TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "Via-X: 1.1 forged\r\n" TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("single hop",
         HEAD "Via: 1.1 proxy.example\r\n" TAIL, 1);
  checks("chain",
         HEAD "Via: 1.0 a.example, 1.1 b.example\r\n"
         TAIL, 1);
  checks("case-insensitive name",
         HEAD "VIA: 1.1 proxy.example\r\n" TAIL, 1);
  checks("pseudonym only",
         HEAD "Via: 1.1 forged\r\n" TAIL, 1);
  checks("empty value",
         HEAD "Via:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Via:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "Via: 1.1 a.example\r\n"
         "Via: 1.1 b.example\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "Via: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Via: 1.1 forged\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-via FAIL %d\n", fails);
    return 1;
  }
  printf("security-via-ok\n");
  return 0;
}
