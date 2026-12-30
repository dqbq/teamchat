/* Unit guard for
   src/security/proxy_security37
   (security-37): absent is the only
   legal Proxy shape on this fetch-
   only POST; URL, empty, duplicate,
   case variants and junk values are
   bad, Proxy-Authorization,
   Proxy-Authenticate and Via are
   not judged here, the name inside
   another field's value is inert,
   and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/proxy_security37.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security37_proxy_bad(buf, len);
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
      HEAD "Content-Length: 27\r\n\r\n"
      "Proxy: http://evil.example";
  checks("absent", HEAD TAIL, 0);
  checks("proxy-authorization is not the field",
         HEAD "Proxy-Authorization: Basic abc\r\n"
         TAIL, 0);
  checks("proxy-authenticate is not the field",
         HEAD "Proxy-Authenticate: Basic\r\n" TAIL, 0);
  checks("via is not the field",
         HEAD "Via: 1.1 proxy.example\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: Proxy: http://evil.example\r\n" TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "Proxy-X: http://evil.example\r\n" TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("single proxy url",
         HEAD "Proxy: http://evil.example:8080\r\n" TAIL, 1);
  checks("host port",
         HEAD "Proxy: evil.example:8080\r\n"
         TAIL, 1);
  checks("case-insensitive name",
         HEAD "PROXY: http://evil.example\r\n" TAIL, 1);
  checks("bare host",
         HEAD "Proxy: evil.example\r\n" TAIL, 1);
  checks("empty value",
         HEAD "Proxy:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Proxy:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "Proxy: http://a.example\r\n"
         "Proxy: http://b.example\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "Proxy: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Proxy: http://evil.example\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-proxy FAIL %d\n", fails);
    return 1;
  }
  printf("security-proxy-ok\n");
  return 0;
}
