/* Unit guard for
   src/security/method_override_security28
   (security-28): absent is the only legal
   X-HTTP-Method-Override shape on this
   fetch-only POST; "PUT"/"DELETE"/"GET"
   (masquerade claims), empty value,
   duplicate, list, parameterised or
   unknown values are bad, the token
   inside another field's value is inert,
   and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/method_override_security28.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got =
      tc_security28_method_override_bad(buf, len);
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

int main(void) {
  static const char body_bad[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 30\r\n\r\n"
      "X-HTTP-Method-Override: DELETE";
  checks("absent", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("put claim", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "X-HTTP-Method-Override: PUT\r\n\r\n", 1);
  checks("delete claim",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method-Override: DELETE\r\n\r\n", 1);
  checks("name case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-METHOD-OVERRIDE: PUT\r\n\r\n", 1);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method-Override:PUT\r\n\r\n", 1);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method-Override:\tPUT \t\r\n\r\n", 1);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nX-HTTP-Method-Override: PUT\n\n",
         1);
  checks("token in another value is inert",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Note: X-HTTP-Method-Override: PUT\r\n"
         "\r\n", 0);
  checks("x-method-override is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Method-Override: PUT\r\n\r\n", 0);
  checks("x-http-method is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method: PUT\r\n\r\n", 0);
  checks("get claim", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "X-HTTP-Method-Override: GET\r\n\r\n", 1);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("empty value",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method-Override:\r\n\r\n", 1);
  checks("blank value",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method-Override:   \r\n\r\n", 1);
  checks("duplicate identical",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method-Override: PUT\r\n"
         "X-HTTP-Method-Override: PUT\r\n\r\n", 1);
  checks("comma list",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method-Override: PUT, DELETE\r\n"
         "\r\n", 1);
  checks("unknown token",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-HTTP-Method-Override: banana\r\n\r\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-method-override FAIL %d\n",
           fails);
    return 1;
  }
  printf("security-method-override-ok\n");
  return 0;
}
