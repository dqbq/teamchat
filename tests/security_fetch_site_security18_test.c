/* Unit guard for src/security/fetch_site_security18
   (security-18): absent, exactly one "same-origin" or
   "none" are the only legal Sec-Fetch-Site shapes;
   cross-site, same-site, empty, duplicate, list,
   parameterised or unknown values are bad, the token
   inside another field's value is inert, and the body
   is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/fetch_site_security18.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security18_fetch_site_bad(buf, len);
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
  static const char body_cross[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 26\r\n\r\nSec-Fetch-Site: cross-site";
  checks("absent", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("same-origin", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Site: same-origin\r\n\r\n", 0);
  checks("none", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Site: none\r\n\r\n", 0);
  checks("name and value case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "SEC-FETCH-SITE: Same-Origin\r\n\r\n", 0);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Site:none\r\n\r\n", 0);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Site:\tsame-origin \t\r\n\r\n", 0);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nSec-Fetch-Site: same-origin\n\n", 0);
  checks("token in another value is inert",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Note: cross-site\r\n\r\n", 0);
  checks("x-sec-fetch-site is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Sec-Fetch-Site: cross-site\r\n\r\n", 0);
  check("field line in body inert", body_cross,
        sizeof body_cross - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("cross-site", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Site: cross-site\r\n\r\n", 1);
  checks("same-site sibling", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Site: same-site\r\n\r\n", 1);
  checks("empty value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Site:\r\n\r\n", 1);
  checks("blank value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Site:   \r\n\r\n", 1);
  checks("duplicate identical",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Site: same-origin\r\n"
         "Sec-Fetch-Site: same-origin\r\n\r\n", 1);
  checks("duplicate differing",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Site: same-origin\r\n"
         "Sec-Fetch-Site: cross-site\r\n\r\n", 1);
  checks("comma list", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Site: same-origin, none\r\n\r\n", 1);
  checks("parameterised", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Site: same-origin;x=1\r\n\r\n", 1);
  checks("prefixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Site: xsame-origin\r\n\r\n", 1);
  checks("suffixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Site: same-originx\r\n\r\n", 1);
  checks("unknown token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Site: banana\r\n\r\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-fetch-site FAIL %d\n", fails);
    return 1;
  }
  printf("security-fetch-site-ok\n");
  return 0;
}
