/* Unit guard for
   src/security/x_forwarded_user_security41
   (security-41): absent is the only
   legal X-Forwarded-User shape on this
   fetch-only POST; username, email,
   empty, duplicate, case variants and
   junk values are bad, X-Original-URL
   and Proxy are not judged here, the
   name inside another field's value
   is inert, and the body is never
   scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/x_forwarded_user_security41.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security41_x_forwarded_user_bad(buf, len);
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
      HEAD "Content-Length: 21\r\n\r\n"
      "X-Forwarded-User: you";
  checks("absent", HEAD TAIL, 0);
  checks("x-original-url is not the field",
         HEAD "X-Original-URL: /admin\r\n" TAIL, 0);
  checks("proxy is not the field",
         HEAD "Proxy: http://evil.example\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: X-Forwarded-User: you\r\n"
         TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "X-Forwarded-User-X: you\r\n" TAIL, 0);
  checks("near-miss shorter name inert",
         HEAD "X-Forwarded: you\r\n" TAIL, 0);
  checks("ngrok forwarded-for inert",
         HEAD "X-Forwarded-For: 1.2.3.4\r\n"
         TAIL, 0);
  checks("ngrok forwarded-proto inert",
         HEAD "X-Forwarded-Proto: https\r\n"
         TAIL, 0);
  checks("ngrok forwarded-host inert",
         HEAD "X-Forwarded-Host: x.ngrok.app\r\n"
         TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("single username",
         HEAD "X-Forwarded-User: you\r\n" TAIL, 1);
  checks("email value",
         HEAD "X-Forwarded-User: "
         "owner@evil.example\r\n" TAIL, 1);
  checks("case-insensitive name",
         HEAD "X-FORWARDED-USER: you\r\n" TAIL, 1);
  checks("own name still refused",
         HEAD "X-Forwarded-User: security-41\r\n"
         TAIL, 1);
  checks("empty value",
         HEAD "X-Forwarded-User:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "X-Forwarded-User:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "X-Forwarded-User: alice\r\n"
         "X-Forwarded-User: bob\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "X-Forwarded-User: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "X-Forwarded-User: you\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-x-forwarded-user FAIL %d\n", fails);
    return 1;
  }
  printf("security-x-forwarded-user-ok\n");
  return 0;
}
