/* Unit guard for
   src/security/proxy_connection_security30
   (security-30): absent is the only legal
   Proxy-Connection shape on this fetch-only
   POST; keep-alive/close addressed to a
   proxy, a sensitive strip list, empty,
   duplicate, case variants and junk values
   are bad, Connection stays security-29's,
   the name inside another field's value is
   inert, and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/proxy_connection_security30.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security30_proxy_connection_bad(buf, len);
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
      HEAD "Content-Length: 29\r\n\r\n"
      "Proxy-Connection: keep-alive";
  checks("absent", HEAD TAIL, 0);
  checks("connection is not the field",
         HEAD "Connection: keep-alive\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: Proxy-Connection: close\r\n"
         TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "Proxy-Connection-X: close\r\n" TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("keep-alive to proxy",
         HEAD "Proxy-Connection: keep-alive\r\n"
         TAIL, 1);
  checks("close to proxy",
         HEAD "Proxy-Connection: close\r\n" TAIL, 1);
  checks("case-insensitive name",
         HEAD "PROXY-CONNECTION: Keep-Alive\r\n"
         TAIL, 1);
  checks("authorization strip list",
         HEAD "Proxy-Connection: Authorization\r\n"
         TAIL, 1);
  checks("cookie strip list",
         HEAD "Proxy-Connection: cookie\r\n" TAIL, 1);
  checks("owner-token strip list",
         HEAD "Proxy-Connection: X-Owner-Token\r\n"
         TAIL, 1);
  checks("empty value",
         HEAD "Proxy-Connection:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Proxy-Connection:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "Proxy-Connection: keep-alive\r\n"
         "Proxy-Connection: close\r\n" TAIL, 1);
  checks("unknown token",
         HEAD "Proxy-Connection: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Proxy-Connection: close\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-proxy-connection FAIL %d\n",
           fails);
    return 1;
  }
  printf("security-proxy-connection-ok\n");
  return 0;
}
