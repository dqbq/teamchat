/* Unit guard for
   src/security/proxy_authorization_security32
   (security-32): absent is the only legal
   Proxy-Authorization shape on this
   fetch-only POST; Basic/Bearer, empty,
   duplicate, case variants and junk values
   are bad, Authorization is not judged,
   the name inside another field's value is
   inert, and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/proxy_authorization_security32.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security32_proxy_authorization_bad(buf, len);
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
      HEAD "Content-Length: 24\r\n\r\n"
      "Proxy-Authorization: Basic eA==";
  checks("absent", HEAD TAIL, 0);
  checks("authorization is not the field",
         HEAD "Authorization: Bearer x\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: Proxy-Authorization: x\r\n"
         TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "Proxy-Authorization-X: x\r\n" TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("basic credentials",
         HEAD "Proxy-Authorization: Basic eA==\r\n" TAIL, 1);
  checks("bearer credentials",
         HEAD "Proxy-Authorization: Bearer x\r\n"
         TAIL, 1);
  checks("case-insensitive name",
         HEAD "PROXY-AUTHORIZATION: Basic eA==\r\n" TAIL, 1);
  checks("bare token value",
         HEAD "Proxy-Authorization: x\r\n" TAIL, 1);
  checks("empty value",
         HEAD "Proxy-Authorization:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Proxy-Authorization:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "Proxy-Authorization: Basic eA==\r\n"
         "Proxy-Authorization: Bearer y\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "Proxy-Authorization: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Proxy-Authorization: Basic eA==\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-proxy-authorization FAIL %d\n", fails);
    return 1;
  }
  printf("security-proxy-authorization-ok\n");
  return 0;
}
