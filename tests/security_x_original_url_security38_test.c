/* Unit guard for
   src/security/x_original_url_security38
   (security-38): absent is the only
   legal X-Original-URL shape on this
   fetch-only POST; path, full URL,
   empty, duplicate, case variants and
   junk values are bad, X-Rewrite-URL
   and Proxy are not judged here, the
   name inside another field's value
   is inert, and the body is never
   scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/x_original_url_security38.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security38_x_original_url_bad(buf, len);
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
      HEAD "Content-Length: 22\r\n\r\n"
      "X-Original-URL: /admin";
  checks("absent", HEAD TAIL, 0);
  checks("x-rewrite-url is not the field",
         HEAD "X-Rewrite-URL: /admin\r\n" TAIL, 0);
  checks("proxy is not the field",
         HEAD "Proxy: http://evil.example\r\n" TAIL, 0);
  checks("name in another value is inert",
         HEAD "X-Note: X-Original-URL: /admin\r\n"
         TAIL, 0);
  checks("near-miss longer name inert",
         HEAD "X-Original-URL-X: /admin\r\n" TAIL, 0);
  checks("near-miss shorter name inert",
         HEAD "X-Original: /admin\r\n" TAIL, 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("single path",
         HEAD "X-Original-URL: /admin\r\n" TAIL, 1);
  checks("full url",
         HEAD "X-Original-URL: "
         "http://evil.example/admin\r\n" TAIL, 1);
  checks("case-insensitive name",
         HEAD "X-ORIGINAL-URL: /admin\r\n" TAIL, 1);
  checks("same path still refused",
         HEAD "X-Original-URL: /api/post\r\n" TAIL, 1);
  checks("empty value",
         HEAD "X-Original-URL:\r\n" TAIL, 1);
  checks("blank value",
         HEAD "X-Original-URL:   \r\n" TAIL, 1);
  checks("duplicate fields",
         HEAD "X-Original-URL: /a\r\n"
         "X-Original-URL: /b\r\n" TAIL, 1);
  checks("unknown value",
         HEAD "X-Original-URL: banana\r\n" TAIL, 1);
  checks("lf endings",
         "POST /api/post HTTP/1.1\nHost: x\n"
         "X-Original-URL: /admin\n\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-x-original-url FAIL %d\n", fails);
    return 1;
  }
  printf("security-x-original-url-ok\n");
  return 0;
}
