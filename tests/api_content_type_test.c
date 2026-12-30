/* api-11: Content-Type header line formatting, strict
   media-type grammar, fail closed to text/plain. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/api/content_type.h"

static void ok(const char *type, const char *want){
  char buf[96];
  memset(buf, 'x', sizeof buf);
  assert(tc_api_content_type_header(type, buf,
                                    sizeof buf) == 1);
  assert(strcmp(buf, want) == 0);
}
static void bad(const char *type){
  char buf[96];
  memset(buf, 'x', sizeof buf);
  assert(tc_api_content_type_header(type, buf,
                                    sizeof buf) == 0);
  assert(strcmp(buf,
    "Content-Type: text/plain\r\n") == 0);
}
int main(void){
  /* The exact types this server sends today, byte for
     byte, plus a parameterised and a token-rich type. */
  ok("text/html", "Content-Type: text/html\r\n");
  ok("text/plain", "Content-Type: text/plain\r\n");
  ok("text/plain; charset=utf-8",
     "Content-Type: text/plain; charset=utf-8\r\n");
  ok("application/vnd.api+json; version=1; q=0-9",
     "Content-Type: application/vnd.api+json; "
     "version=1; q=0-9\r\n");
  /* Fail closed: a bad type is described plainly, and its
     bytes -- above all CR/LF header injection -- never
     reach the wire. */
  bad(NULL);
  bad("");
  bad("text");
  bad("text/");
  bad("/plain");
  bad("text / plain");
  bad("text/plain\r\nX-Evil: 1");
  bad("text/plain\nX-Evil: 1");
  bad("text/plain: x");
  bad("text/plain;");
  bad("text/plain;charset=utf-8");
  bad("text/plain; charset");
  bad("text/plain; charset=");
  bad("text/plain; charset=\"utf-8\"");
  bad("text/plain; charset=utf 8");
  bad("text/plain; charset=utf-8 ");
  /* Over the 64-byte cap, however grammatical. */
  {
    char long_type[80];
    strcpy(long_type, "text/");
    memset(long_type + 5, 'a', 60);
    long_type[65] = 0;
    bad(long_type);
  }
  /* Buffer discipline: exact fit works, one byte short or
     no buffer at all writes no truncated line; the
     fallback has the same exact-fit rule. */
  {
    char exact[26]; /* 25-byte line + NUL */
    assert(tc_api_content_type_header("text/html", exact,
                                      sizeof exact) == 1);
    assert(strcmp(exact,
      "Content-Type: text/html\r\n") == 0);
    char short_buf[25];
    memset(short_buf, 'x', sizeof short_buf);
    assert(tc_api_content_type_header("text/html",
      short_buf, sizeof short_buf) == 0);
    assert(short_buf[0] == 0);
    char fb_exact[27]; /* 26-byte fallback + NUL */
    assert(tc_api_content_type_header(NULL, fb_exact,
                                      sizeof fb_exact) == 0);
    assert(strcmp(fb_exact,
      "Content-Type: text/plain\r\n") == 0);
    char fb_short[26];
    memset(fb_short, 'x', sizeof fb_short);
    assert(tc_api_content_type_header(NULL, fb_short,
                                      sizeof fb_short) == 0);
    assert(fb_short[0] == 0);
    assert(tc_api_content_type_header("text/html", NULL,
                                      64) == 0);
    assert(tc_api_content_type_header("text/html", exact,
                                      0) == 0);
  }
  printf("api-content-type-ok\n");
  return 0;
}
