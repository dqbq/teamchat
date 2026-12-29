/* security-01: escape module contract (src/security/escape.h).
   Pins the exact entities the PAGE esc() already emits, plus
   the truncation rules a fixed-buffer caller relies on. */
#include <stdio.h>
#include <string.h>

#include "../src/security/escape.h"
#include "../src/security/escape_js.h"

static int fails = 0;
#define CHECK(cond) do { \
    if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); fails++; } \
  } while (0)

int main(void) {
  char buf[128];

  /* All five escapes, exact entity spelling. */
  size_t n = tc_escape_html(buf, sizeof buf, "<a href=\"x\">&'</a>");
  CHECK(strcmp(buf, "&lt;a href=&quot;x&quot;&gt;&amp;&#39;&lt;/a&gt;") == 0);
  CHECK(n == strlen(buf));

  /* Plain text and UTF-8 pass through byte-for-byte. */
  n = tc_escape_html(buf, sizeof buf, "hello \xe0\xa6\xac\xe0\xa6\xbe");
  CHECK(strcmp(buf, "hello \xe0\xa6\xac\xe0\xa6\xbe") == 0);
  CHECK(n == strlen(buf));

  /* Empty and NULL source. */
  CHECK(tc_escape_html(buf, sizeof buf, "") == 0 && buf[0] == '\0');
  CHECK(tc_escape_html(buf, sizeof buf, NULL) == 0 && buf[0] == '\0');

  /* Measure-only: NULL dst / zero cap still returns full length. */
  CHECK(tc_escape_html(NULL, 0, "<&>") == 13); /* &lt;&amp;&gt; */
  CHECK(tc_escape_html(buf, 0, "<&>") == 13);

  /* Truncation never splits an entity: "&lt;" is 4 + NUL = 5,
     so it fits whole in 5 and the trailing x is dropped;
     in 4 it is omitted whole, never "&l". */
  char small[5];
  n = tc_escape_html(small, sizeof small, "<x");
  CHECK(n == 5);                    /* &lt; + x */
  CHECK(strcmp(small, "&lt;") == 0);
  char tiny[4];
  n = tc_escape_html(tiny, sizeof tiny, "<x");
  CHECK(n == 5 && strcmp(tiny, "") == 0);
  char exact[6];
  n = tc_escape_html(exact, sizeof exact, "<x");
  CHECK(n == 5 && strcmp(exact, "&lt;x") == 0);

  /* Truncated output is a clean prefix: later plain bytes that
     would fit are not spliced in after a dropped entity. */
  char pre[4];
  n = tc_escape_html(pre, sizeof pre, "a<b");
  CHECK(n == 6);                    /* a + &lt; + b */
  CHECK(strcmp(pre, "a") == 0);

  /* cap 1: only the NUL fits. */
  char one[1] = {'z'};
  CHECK(tc_escape_html(one, sizeof one, "abc") == 3 && one[0] == '\0');

  /* PAGE wiring parity: the JS esc() teamserver.c splices into
     PAGE (TC_ESCAPE_JS) must define esc and carry exactly the
     entities tc_escape_html emits, one per escaped char, so the
     C and JS truths cannot drift apart. */
  CHECK(strstr(TC_ESCAPE_JS, "const esc=") != NULL);
  CHECK(strstr(TC_ESCAPE_JS, "/[&<>]/g") != NULL);
  CHECK(strstr(TC_ESCAPE_JS, "/\"/g") != NULL);
  CHECK(strstr(TC_ESCAPE_JS, "/'/g") != NULL);
  {
    const char *chars = "&<>\"'";
    for (int i = 0; chars[i]; i++) {
      char one_in[2] = {chars[i], '\0'};
      char entity[16];
      tc_escape_html(entity, sizeof entity, one_in);
      CHECK(entity[0] == '&');
      CHECK(strstr(TC_ESCAPE_JS, entity) != NULL);
    }
  }

  if (fails) { printf("security-escape FAIL %d\n", fails); return 1; }
  printf("security-escape-ok\n");
  return 0;
}
