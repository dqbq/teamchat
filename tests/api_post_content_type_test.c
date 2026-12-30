/* api-12: declared Content-Type on a form POST --
   absent or the one form type allowed, anything else
   declared refused (415 at the entry point). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/post_content_type.h"

static void ok(const char *req) {
  assert(tc_api_post_content_type_bad(req,
                                      strlen(req)) ==
         0);
}
static void bad(const char *req) {
  assert(tc_api_post_content_type_bad(req,
                                      strlen(req)) ==
         1);
}
int main(void) {
  /* Absent stays allowed: legacy clients declare
     nothing, and other fields are inert. */
  ok("POST /x HTTP/1.1\r\nHost: x\r\n\r\nroom=a");
  ok("POST /x HTTP/1.1\r\nHost: x\r\n"
     "X-Note: application/json\r\n\r\n");
  ok("POST /x HTTP/1.1\r\n"
     "X-Content-Type: application/json\r\n\r\n");
  /* The one legal declared form type, bare, cased,
     OWS-padded, and with the one charset parameter. */
  ok("POST /x HTTP/1.1\r\nContent-Type: "
     "application/x-www-form-urlencoded\r\n\r\n");
  ok("POST /x HTTP/1.1\r\ncontent-type:"
     "Application/X-WWW-Form-Urlencoded\r\n\r\n");
  ok("POST /x HTTP/1.1\r\nContent-Type:  "
     "application/x-www-form-urlencoded \t\r\n\r\n");
  ok("POST /x HTTP/1.1\r\nContent-Type: "
     "application/x-www-form-urlencoded; "
     "charset=utf-8\r\n\r\n");
  ok("POST /x HTTP/1.1\r\nContent-Type: "
     "application/x-www-form-urlencoded;charset=UTF-8"
     "\r\n\r\n");
  ok("POST /x HTTP/1.1\nContent-Type: "
     "application/x-www-form-urlencoded\n\n");
  /* A Content-Type line in the body is inert. */
  ok("POST /x HTTP/1.1\r\nContent-Length: 30\r\n\r\n"
     "Content-Type: application/json");
  /* Other declared types are refused, never misread
     as form fields. */
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/json\r\n\r\n{}");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "text/plain\r\n\r\nroom=a");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "multipart/form-data; boundary=abc\r\n\r\n");
  /* Empty, duplicate (even identical), prefix and
     trailing-junk shapes are refused. */
  bad("POST /x HTTP/1.1\r\nContent-Type:\r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: \r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencoded\r\n"
      "Content-Type: "
      "application/x-www-form-urlencoded\r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencodedx\r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencoded junk\r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencoded;\r\n\r\n");
  /* Only the one charset parameter: unknown, repeated,
     empty, quoted and valueless parameters refused. */
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencoded; "
      "boundary=abc\r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencoded; "
      "charset=utf-8; charset=utf-8\r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencoded; "
      "charset=\r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencoded; "
      "charset=\"utf-8\"\r\n\r\n");
  bad("POST /x HTTP/1.1\r\nContent-Type: "
      "application/x-www-form-urlencoded; "
      "charset\r\n\r\n");
  /* Buffer rules: unverifiable is bad, empty is left
     to the request-line guard. */
  assert(tc_api_post_content_type_bad(NULL, 3) == 1);
  assert(tc_api_post_content_type_bad(NULL, 0) == 0);
  assert(tc_api_post_content_type_bad("", 0) == 0);
  printf("api-post-content-type-ok\n");
  return 0;
}
