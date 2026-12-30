/* Unit guard for
   src/security/keep_alive_security31
   (security-31): absent is the only legal
   Keep-Alive shape on this fetch-only
   POST; timeout/max parameters, empty,
   duplicate, case variants and junk values
   are bad, Connection stays security-29's,
   the name inside another field's value is
   inert, and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/keep_alive_security31.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security31_keep_alive_bad(buf, len);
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
      "Keep-Alive: timeout=5";
  checks("absent", HEAD TAIL, 0);
  checks("connection token is not the field",
         HEAD "Connection: keep-alive\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: Keep-Alive: timeout=5\r\n"
         TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "Keep-Alive-X: timeout=5\r\n" TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("timeout parameter",
         HEAD "Keep-Alive: timeout=5\r\n" TAIL, 1);
  checks("timeout and max parameters",
         HEAD "Keep-Alive: timeout=5, max=100\r\n"
         TAIL, 1);
  checks("case-insensitive name",
         HEAD "KEEP-ALIVE: Timeout=5\r\n" TAIL, 1);
  checks("bare token value",
         HEAD "Keep-Alive: keep-alive\r\n" TAIL, 1);
  checks("empty value",
         HEAD "Keep-Alive:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Keep-Alive:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "Keep-Alive: timeout=5\r\n"
         "Keep-Alive: max=10\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "Keep-Alive: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Keep-Alive: timeout=5\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-keep-alive FAIL %d\n", fails);
    return 1;
  }
  printf("security-keep-alive-ok\n");
  return 0;
}
