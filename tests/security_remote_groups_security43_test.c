/* Unit guard for
   src/security/remote_groups_security43
   (security-43): absent is the only
   legal Remote-Groups shape on this
   fetch-only POST; one group, a
   comma list,
   empty, duplicate, case variants and
   junk values are bad, X-Remote-Groups
   and Remote-User are not judged
   here, the name inside another
   field's value is inert, and the
   body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/remote_groups_security43.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security43_remote_groups_bad(buf, len);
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
      "Remote-Groups: admins";
  checks("absent", HEAD TAIL, 0);
  checks("x-remote-groups is not the field",
         HEAD "X-Remote-Groups: admins\r\n" TAIL, 0);
  checks("remote-user is not the field",
         HEAD "Remote-User: you\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: Remote-Groups: admins\r\n"
         TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "Remote-Groups-X: admins\r\n" TAIL, 0);
  checks("near-miss shorter name inert",
         HEAD "Remote: admins\r\n" TAIL, 0);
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

  checks("single group",
         HEAD "Remote-Groups: admins\r\n" TAIL, 1);
  checks("comma list",
         HEAD "Remote-Groups: "
         "admins,devs\r\n" TAIL, 1);
  checks("case-insensitive name",
         HEAD "REMOTE-GROUPS: admins\r\n" TAIL, 1);
  checks("own group still refused",
         HEAD "Remote-Groups: security\r\n"
         TAIL, 1);
  checks("empty value",
         HEAD "Remote-Groups:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "Remote-Groups:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "Remote-Groups: admins\r\n"
         "Remote-Groups: devs\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "Remote-Groups: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "Remote-Groups: admins\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-remote-groups FAIL %d\n", fails);
    return 1;
  }
  printf("security-remote-groups-ok\n");
  return 0;
}
