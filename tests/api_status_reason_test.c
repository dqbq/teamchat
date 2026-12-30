/* api-08: status/reason pairing, single truth for every
   send_resp_status call site in the server entry point. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/status_reason.h"

static void eq(int status, const char *want){
  const char *got = tc_api_status_reason(status);
  assert(got != NULL);
  assert(strcmp(got, want) == 0);
}
int main(void){
  /* Every status the server emits, phrase exactly as the call
     sites spelled it before extraction. */
  eq(200, "OK");
  eq(304, "Not Modified");
  eq(400, "Bad Request");
  eq(403, "Forbidden");
  eq(404, "Not Found");
  eq(405, "Method Not Allowed");
  eq(406, "Not Acceptable");
  eq(412, "Precondition Failed");
  eq(413, "Payload Too Large");
  eq(415, "Unsupported Media Type");
  eq(417, "Expectation Failed");
  eq(500, "Internal Server Error");
  eq(504, "Gateway Timeout");
  /* Codes the server does not send are never guessed at: a
     future status must extend the table deliberately. */
  eq(100, "Unknown");
  eq(201, "Unknown");
  eq(301, "Unknown");
  eq(418, "Unknown");
  eq(502, "Unknown");
  eq(0, "Unknown");
  eq(-1, "Unknown");
  printf("api-status-reason-ok\n");
  return 0;
}
