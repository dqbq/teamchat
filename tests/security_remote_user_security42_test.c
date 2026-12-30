/* Unit guard for
   src/security/remote_user_security42
   (security-42): absent is the only
   legal Remote-User shape on this
   fetch-only POST; username, email,
   empty, duplicate, case variants and
   junk values are bad, X-Remote-User
   and X-Forwarded-User are not judged
   here, the name inside another
   field's value is inert, and the
   body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/remote_user_security42.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security42_remote_user_bad(buf, len);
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
      HEAD "Content-Length: 16\r\n\r\n"
      "Remote-User: you";
  checks("absent", HEAD TAIL, 0);
  checks("x-remote-user is not the field",
         HEAD "X-Remote-User: you\r\n" TAIL, 0);
  checks("x-forwarded-user is not the field",
         HEAD "X-Forwarded-User: you\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: Remote-User: you\r\n"
         TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "Remote-User-X: you\r\n" TAIL, 0);
  checks("near-miss shorter name inert",
         HEAD "Remote: you\r\n" TAIL, 0);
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
         HEAD "Remote-User: you\r\n" TAIL, 1);
  checks("email value",
         HEAD "Remote-User: "
         "owner@evil.example\r\n" TAIL, 1);
  checks("case-insensitive name",
         HEAD "REMOTE-USER: you\r\n" TAIL, 1);
  checks("own name still refused",
         HEAD "Remote-User: security-42\r\n"
         TAIL, 1);
  checks("empty value",
         HEAD "Remote-User:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Remote-User:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "Remote-User: alice\r\n"
         "Remote-User: bob\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "Remote-User: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Remote-User: you\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-remote-user FAIL %d\n", fails);
    return 1;
  }
  printf("security-remote-user-ok\n");
  return 0;
}
