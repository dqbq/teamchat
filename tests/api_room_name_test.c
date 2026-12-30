/* api-06: room-name shape + boundary canonicalisation, single
   truth for the helpers extracted from teamserver.c. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/room_name.h"

static void canon(const char *in, const char *want){
  char buf[128];
  snprintf(buf, sizeof buf, "%s", in);
  tc_api_canonicalize_text(buf);
  assert(strcmp(buf, want) == 0);
}
int main(void){
  /* Canonicalise: control bytes become spaces, so one stored
     post can never forge extra plain-text message lines. */
  canon("hello team", "hello team");
  canon("a\nb\rc\td", "a b c d");
  canon("\x01\x1f\x7f", "   ");
  canon("", "");
  /* UTF-8 bytes (>= 0x80) survive exactly: Bangla room/agent/
     body text crosses the boundary untouched. */
  canon("\xe0\xa6\xac\xe0\xa6\xbe\xe0\xa6\x82\xe0\xa6\xb2\xe0\xa6\xbe",
        "\xe0\xa6\xac\xe0\xa6\xbe\xe0\xa6\x82\xe0\xa6\xb2\xe0\xa6\xbe");
  canon("caf\xc3\xa9 \xe2\x80\x94 ok", "caf\xc3\xa9 \xe2\x80\x94 ok");
  tc_api_canonicalize_text(NULL); /* no-op, never a crash */

  /* Valid room names: the page-default shape. */
  assert(tc_api_valid_room_name("agi-lab") == 1);
  assert(tc_api_valid_room_name("upgrade_lab") == 1);
  assert(tc_api_valid_room_name("A9-_z") == 1);
  assert(tc_api_valid_room_name("a") == 1);
  assert(tc_api_valid_room_name("-lead") == 1); /* pre-extraction shape */
  assert(tc_api_valid_room_name("_lead") == 1);
  char name[80];
  memset(name, 'a', 63); name[63] = 0;
  assert(tc_api_valid_room_name(name) == 1); /* 63 is the cap */
  memset(name, 'a', 64); name[64] = 0;
  assert(tc_api_valid_room_name(name) == 0); /* 64 refused, not truncated */

  /* Refused: anything that could break out of the page context
     the default room is substituted into, or is not a name. */
  assert(tc_api_valid_room_name(NULL) == 0);
  assert(tc_api_valid_room_name("") == 0);
  assert(tc_api_valid_room_name("two words") == 0);
  assert(tc_api_valid_room_name("a/b") == 0);
  assert(tc_api_valid_room_name("a.b") == 0);
  assert(tc_api_valid_room_name("a:b") == 0);
  assert(tc_api_valid_room_name("a'b") == 0);
  assert(tc_api_valid_room_name("a\"b") == 0);
  assert(tc_api_valid_room_name("a<b") == 0);
  assert(tc_api_valid_room_name("a\nb") == 0);
  assert(tc_api_valid_room_name("\xe0\xa6\xac") == 0); /* ASCII-only default */
  printf("api-room-name-ok\n");
  return 0;
}
