/* Unit guard for
   src/security/sec_purpose_security24
   (security-24): absent is the only legal
   Sec-Purpose shape on this fetch-only POST;
   "prefetch" (speculative-only),
   "prefetch;prerender", empty value,
   duplicate, list, parameterised or unknown
   values are bad, the token inside another
   field's value is inert, and the body is
   never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/sec_purpose_security24.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security24_sec_purpose_bad(buf, len);
  if (got != want) {
    printf("FAIL %s: bad %d want %d\n", label, got, want);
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
      "Content-Length: 21\r\n\r\nSec-Purpose: prefetch";
  checks("absent", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("prefetch claim", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Purpose: prefetch\r\n\r\n", 1);
  checks("prerender claim", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Purpose: prefetch;prerender\r\n\r\n", 1);
  checks("name case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "SEC-PURPOSE: prefetch\r\n\r\n", 1);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Purpose:prefetch\r\n\r\n", 1);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Purpose:\tprefetch \t\r\n\r\n", 1);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nSec-Purpose: prefetch\n\n", 1);
  checks("token in another value is inert",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Note: Sec-Purpose: prefetch\r\n\r\n", 0);
  checks("x-sec-purpose is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Sec-Purpose: prefetch\r\n\r\n", 0);
  checks("purpose alone is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Purpose: prefetch\r\n\r\n", 0);
  check("field line in body inert", body_bad,
        sizeof body_bad - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("empty value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Purpose:\r\n\r\n", 1);
  checks("blank value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Purpose:   \r\n\r\n", 1);
  checks("duplicate identical",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Purpose: prefetch\r\n"
         "Sec-Purpose: prefetch\r\n\r\n", 1);
  checks("comma list", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Purpose: prefetch, prerender\r\n\r\n", 1);
  checks("unknown token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Purpose: banana\r\n\r\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-sec-purpose FAIL %d\n", fails);
    return 1;
  }
  printf("security-sec-purpose-ok\n");
  return 0;
}
