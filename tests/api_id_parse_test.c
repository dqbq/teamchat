/* api-05: strict positive-id parse, single truth for the four
   CLI id sites (task-status, replies, message, task). */
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/id_parse.h"

static void ok(const char *s, long want){
  long out = -1;
  assert(tc_api_parse_id(s, &out) == 1);
  assert(out == want);
}
static void bad(const char *s){
  long out = -1;
  assert(tc_api_parse_id(s, &out) == 0);
  assert(out == -1); /* untouched on refusal */
}
int main(void){
  ok("1", 1);
  ok("42", 42);
  ok("007", 7); /* leading zeros: pre-extraction strtol shape */
  char buf[64];
  snprintf(buf, sizeof buf, "%ld", LONG_MAX);
  ok(buf, LONG_MAX);
  bad(NULL);
  bad("");
  bad("0");       /* ids start at 1 */
  bad("00");
  bad("-3");      /* sign refused, never read as 3 */
  bad("+3");
  bad(" 3");      /* leading space refused */
  bad("3 ");
  bad("12junk");  /* junk suffix refused, never read as 12 */
  bad("3.0");
  bad("abc");
  /* Overflow: LONG_MAX+1 and a far-past-range id must refuse,
     not saturate to LONG_MAX and pose as a real lookup. */
  snprintf(buf, sizeof buf, "%ld0", LONG_MAX);
  bad(buf);
  bad("99999999999999999999999999999999999");
  assert(tc_api_parse_id("5", NULL) == 0);
  printf("api-id-parse-ok\n");
  return 0;
}
