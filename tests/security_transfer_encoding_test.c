/* Unit guard for src/security/transfer_encoding (security-01):
   any Transfer-Encoding (or near-miss spelling) in the header
   block is present; longer names, values, and the request
   line are not. */
#include <stdio.h>
#include <string.h>
#include "../src/security/transfer_encoding.h"

static int fails;
static void check(const char *label, const char *headers, int want) {
  int got = tc_security_transfer_encoding_present(headers,
                                                  strlen(headers));
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}

int main(void) {
  check("absent", "GET / HTTP/1.1\r\nHost: x\r\n\r\n", 0);
  check("empty", "", 0);
  if (tc_security_transfer_encoding_present(NULL, 0) != 0) {
    printf("FAIL null: want 0\n");
    fails++;
  }
  check("chunked",
        "POST /api/post HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n",
        1);
  check("case-insensitive",
        "POST / HTTP/1.1\nTRANSFER-ENCODING: chunked\n\n", 1);
  check("identity still refused",
        "POST / HTTP/1.1\r\nTransfer-Encoding: identity\r\n\r\n", 1);
  check("empty value still a header",
        "POST / HTTP/1.1\r\nTransfer-Encoding:\r\n\r\n", 1);
  check("space before colon is a near-miss",
        "POST / HTTP/1.1\r\nTransfer-Encoding : chunked\r\n\r\n", 1);
  check("tab before colon is a near-miss",
        "POST / HTTP/1.1\r\nTransfer-Encoding\t: chunked\r\n\r\n", 1);
  check("underscore is a near-miss",
        "POST / HTTP/1.1\r\nTransfer_Encoding: chunked\r\n\r\n", 1);
  check("leading pad is a near-miss",
        "POST / HTTP/1.1\r\n Transfer-Encoding: chunked\r\n\r\n", 1);
  check("later header still scanned",
        "POST / HTTP/1.1\r\nHost: x\r\nContent-Length: 3\r\n"
        "Transfer-Encoding: chunked\r\n\r\n", 1);
  check("longer prefixed name is not it",
        "POST / HTTP/1.1\r\nX-Transfer-Encoding: chunked\r\n\r\n", 0);
  check("longer suffixed name is not it",
        "POST / HTTP/1.1\r\nTransfer-Encoding-Extra: chunked\r\n\r\n",
        0);
  check("name in another value is not a header",
        "POST / HTTP/1.1\r\nX-Note: Transfer-Encoding: chunked\r\n\r\n",
        0);
  check("request line is not a header",
        "Transfer-Encoding: chunked\r\nHost: x\r\n\r\n", 0);
  check("content-length alone is fine",
        "POST / HTTP/1.1\r\nContent-Length: 42\r\n\r\n", 0);
  if (fails) {
    printf("security-transfer-encoding: %d failures\n", fails);
    return 1;
  }
  printf("security-transfer-encoding-ok\n");
  return 0;
}
