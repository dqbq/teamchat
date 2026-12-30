/* api-17: absolute-form target judgement -- the
   path-plus-query an http/https absolute URI names,
   authority dropped, near misses fail closed. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/absolute_form_api17.h"

static void ok(const char *target, const char *want){
  char out[128];
  assert(tc_api_absolute_form_path_api17(
           target, out, sizeof out) == 1);
  assert(!strcmp(out, want));
}

static void bad(const char *target){
  char out[128] = "sentinel";
  assert(tc_api_absolute_form_path_api17(
           target, out, sizeof out) == 0);
  assert(out[0] == 0);
}

int main(void) {
  ok("http://x/api/rooms", "/api/rooms");
  ok("https://chat.example:8443/api/messages?room=lab",
     "/api/messages?room=lab");
  ok("HTTP://X/api/rooms", "/api/rooms");
  ok("http://[::1]:8080/api/agents", "/api/agents");
  ok("http://x", "/");
  ok("http://x/", "/");
  ok("http://x?room=lab", "/?room=lab");
  ok("http://x/api/post", "/api/post");

  /* Other target forms keep their own dispatch. */
  bad("/api/rooms");
  bad("*");
  bad("x:8080");
  bad("");
  bad(NULL);
  /* Another scheme, or a scheme near miss. */
  bad("ftp://x/api/rooms");
  bad("http:/x/api/rooms");
  bad("http//x/api/rooms");
  bad("httpsx://x/api/rooms");
  /* Empty / junk / userinfo authority. */
  bad("http:///api/rooms");
  bad("http://?room=lab");
  bad("http://user@x/api/rooms");
  bad("http://x y/api/rooms");
  bad("http://x\\y/api/rooms");
  /* Fragment, backslash, control bytes in the path. */
  bad("http://x/api/rooms#frag");
  bad("http://x\\api\\rooms");
  bad("http://x/api/rooms\x7f");

  /* Too small an out: fail closed, never truncated;
     exactly fitting succeeds. */
  char tiny[4] = "abc";
  assert(tc_api_absolute_form_path_api17(
           "http://x/api/rooms", tiny, sizeof tiny) == 0);
  assert(tiny[0] == 0);
  char exact[11];
  assert(tc_api_absolute_form_path_api17(
           "http://x/api/rooms", exact, sizeof exact) == 1);
  assert(!strcmp(exact, "/api/rooms"));
  assert(tc_api_absolute_form_path_api17(
           "http://x/api/rooms", NULL, 0) == 0);

  puts("api-absolute-form-api17-ok");
  return 0;
}
