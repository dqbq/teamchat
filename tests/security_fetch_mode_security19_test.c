/* Unit guard for src/security/fetch_mode_security19
   (security-19): absent, exactly one "cors" or
   "same-origin" are the only legal Sec-Fetch-Mode
   shapes; navigate, no-cors, websocket, empty,
   duplicate, list, parameterised or unknown values
   are bad, the token inside another field's value
   is inert, and the body is never scanned. */
#include <stdio.h>
#include <string.h>
#include "../src/security/fetch_mode_security19.h"

static int fails;
static void check(const char *label, const char *buf,
                  size_t len, int want) {
  int got = tc_security19_fetch_mode_bad(buf, len);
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
  static const char body_nav[] =
      "POST /api/post HTTP/1.1\r\nHost: x\r\n"
      "Content-Length: 26\r\n\r\nSec-Fetch-Mode: navigate";
  checks("absent", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n\r\n", 0);
  checks("cors", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Mode: cors\r\n\r\n", 0);
  checks("same-origin", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Mode: same-origin\r\n\r\n", 0);
  checks("name and value case-insensitive",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "SEC-FETCH-MODE: CORS\r\n\r\n", 0);
  checks("no space after colon",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Mode:cors\r\n\r\n", 0);
  checks("tab and trailing ows",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Mode:\tcors \t\r\n\r\n", 0);
  checks("lf endings", "POST /api/post HTTP/1.1\n"
         "Host: x\nSec-Fetch-Mode: cors\n\n", 0);
  checks("token in another value is inert",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Note: navigate\r\n\r\n", 0);
  checks("x-sec-fetch-mode is not the field",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "X-Sec-Fetch-Mode: navigate\r\n\r\n", 0);
  check("field line in body inert", body_nav,
        sizeof body_nav - 1, 0);
  checks("empty buffer", "", 0);
  check("null empty", NULL, 0, 0);

  checks("navigate form", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Mode: navigate\r\n\r\n", 1);
  checks("no-cors fetch", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Mode: no-cors\r\n\r\n", 1);
  checks("websocket", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Mode: websocket\r\n\r\n", 1);
  checks("empty value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Mode:\r\n\r\n", 1);
  checks("blank value", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Mode:   \r\n\r\n", 1);
  checks("duplicate identical",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Mode: cors\r\n"
         "Sec-Fetch-Mode: cors\r\n\r\n", 1);
  checks("duplicate differing",
         "POST /api/post HTTP/1.1\r\nHost: x\r\n"
         "Sec-Fetch-Mode: cors\r\n"
         "Sec-Fetch-Mode: navigate\r\n\r\n", 1);
  checks("comma list", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Mode: cors, same-origin\r\n\r\n", 1);
  checks("parameterised", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Mode: cors;x=1\r\n\r\n", 1);
  checks("prefixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Mode: xcors\r\n\r\n", 1);
  checks("suffixed token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\n"
         "Sec-Fetch-Mode: corsx\r\n\r\n", 1);
  checks("unknown token", "POST /api/post HTTP/1.1\r\n"
         "Host: x\r\nSec-Fetch-Mode: banana\r\n\r\n", 1);
  check("null with length", NULL, 5, 1);

  if (fails) {
    printf("security-fetch-mode FAIL %d\n", fails);
    return 1;
  }
  printf("security-fetch-mode-ok\n");
  return 0;
}
