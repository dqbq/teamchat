/* Unit guard for src/security/fetch_dest_security20
   (security-20): absent, or exactly one "empty",
   are the only legal Sec-Fetch-Dest shapes;
   document, iframe, image, script, empty value,
   duplicate, list, parameterised or unknown values
   are bad, the token inside another field's value
   is inert, and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/fetch_dest_security20.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security20_fetch_dest_bad(buf, len);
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
  static const char body_doc[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 28\r\n\r\nSec-Fetch-Dest: document";
  checks("absent", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("empty dest", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Dest: empty\r\n\r\n", 0);
  checks("name and value case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "SEC-FETCH-DEST: EMPTY\r\n\r\n", 0);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Dest:empty\r\n\r\n", 0);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Dest:\tempty \t\r\n\r\n", 0);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nSec-Fetch-Dest: empty\n\n", 0);
  checks("token in another value is inert",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Note: document\r\n\r\n", 0);
  checks("x-sec-fetch-dest is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Sec-Fetch-Dest: document\r\n\r\n", 0);
  check("field line in body inert", body_doc,
        sizeof body_doc - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("document form", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Dest: document\r\n\r\n", 1);
  checks("iframe embed", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Dest: iframe\r\n\r\n", 1);
  checks("image subresource", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Dest: image\r\n\r\n", 1);
  checks("script subresource", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Dest: script\r\n\r\n", 1);
  checks("empty value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Dest:\r\n\r\n", 1);
  checks("blank value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Dest:   \r\n\r\n", 1);
  checks("duplicate identical",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Dest: empty\r\n"
         "Sec-Fetch-Dest: empty\r\n\r\n", 1);
  checks("duplicate differing",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Dest: empty\r\n"
         "Sec-Fetch-Dest: document\r\n\r\n", 1);
  checks("comma list", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Dest: empty, document\r\n\r\n", 1);
  checks("parameterised", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Dest: empty;x=1\r\n\r\n", 1);
  checks("prefixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Dest: xempty\r\n\r\n", 1);
  checks("suffixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Dest: emptyx\r\n\r\n", 1);
  checks("unknown token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Dest: banana\r\n\r\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-fetch-dest FAIL %d\n", fails);
    return 1;
  }
  printf("security-fetch-dest-ok\n");
  return 0;
}
