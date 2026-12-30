/* Unit guard for
   src/security/connection_security29
   (security-29): absent and benign
   keep-alive/close/upgrade/te token lists
   are the only legal Connection shapes on
   this fetch-only POST; naming a field an
   intermediary would strip (Authorization,
   Cookie, owner-token, Host, framing),
   Connection itself, an unknown token,
   empty value/element, a repeat within or
   across fields, or junk bytes are bad,
   the token inside another field's value
   is inert, and the body is never
   scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/connection_security29.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security29_connection_bad(buf, len);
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
      HEAD "Content-Length: 25\r\n\r\n"
      "Connection: Authorization";
  checks("absent", HEAD TAIL, 0);
  checks("keep-alive",
         HEAD "Connection: keep-alive\r\n" TAIL, 0);
  checks("close", HEAD "Connection: close\r\n" TAIL, 0);
  checks("case-insensitive name and token",
         HEAD "CONNECTION: Keep-Alive\r\n" TAIL, 0);
  checks("upgrade and te list",
         HEAD "Connection: upgrade, te\r\n" TAIL, 0);
  checks("no space, tab ows",
         HEAD "Connection:\tkeep-alive\t\r\n" TAIL, 0);
  checks("two benign fields",
         HEAD "Connection: keep-alive\r\n"
         "Connection: upgrade\r\n" TAIL, 0);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Connection: close\n\n", 0);
  checks("token in another value is inert",
         HEAD "X-Note: Connection: Authorization\r\n"
         TAIL, 0);
  checks("proxy-connection is not the field",
         HEAD "Proxy-Connection: Authorization\r\n"
         TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("authorization strip claim",
         HEAD "Connection: Authorization\r\n" TAIL, 1);
  checks("cookie strip claim",
         HEAD "Connection: cookie\r\n" TAIL, 1);
  checks("owner-token strip claim",
         HEAD "Connection: X-Owner-Token\r\n" TAIL, 1);
  checks("host strip claim",
         HEAD "Connection: Host\r\n" TAIL, 1);
  checks("content-length strip claim",
         HEAD "Connection: Content-Length\r\n" TAIL, 1);
  checks("transfer-encoding strip claim",
         HEAD "Connection: Transfer-Encoding\r\n" TAIL,
         1);
  checks("connection itself",
         HEAD "Connection: Connection\r\n" TAIL, 1);
  checks("forwarded-for strip claim",
         HEAD "Connection: X-Forwarded-For\r\n" TAIL, 1);
  checks("benign plus sensitive list",
         HEAD "Connection: keep-alive, Authorization"
         "\r\n" TAIL, 1);
  checks("unknown token",
         HEAD "Connection: banana\r\n" TAIL, 1);
  checks("empty value", HEAD "Connection:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Connection:   \r\n" TAIL, 1);
  checks("empty element",
         HEAD "Connection: keep-alive,,close\r\n" TAIL,
         1);
  checks("trailing comma",
         HEAD "Connection: keep-alive,\r\n" TAIL, 1);
  checks("leading comma",
         HEAD "Connection: ,close\r\n" TAIL, 1);
  checks("duplicate token",
         HEAD "Connection: keep-alive, keep-alive\r\n"
         TAIL, 1);
  checks("duplicate across fields",
         HEAD "Connection: close\r\n"
         "Connection: CLOSE\r\n" TAIL, 1);
  checks("space inside token",
         HEAD "Connection: keep alive\r\n" TAIL, 1);
  checks("parameterised token",
         HEAD "Connection: keep-alive; x=1\r\n" TAIL, 1);
  checks("control byte in token",
         HEAD "Connection: keep-\x01" "alive\r\n" TAIL,
         1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-connection FAIL %d\n", fails);
    return 1;
  }
  printf("security-connection-ok\n");
  return 0;
}
