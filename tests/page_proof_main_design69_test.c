/* PAGE proof margin/outer-spacing morphology
   guard (design-69, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 68 (padding inset), 60
   (spacing-scale steps) and 52 (shorthand
   arity/reset): none bind the margin family
   as one morphology. It is 3 of 104 proof
   declarations, all base layer: 2 shorthand
   (card heading, room title) and the sole
   longhand margin-top (message body).
   Heading shorthand is 0 0 space-3 (only a
   bottom gap under the meta label), room
   title is a bare 0 reset, body top is
   space-2. No auto centring, no negative
   pull, no px/%/calc, and no other margin
   longhand, so no side can be re-spaced
   alone under the owner while spacing
   guards stay green. Narrow, contrast,
   motion and forced layers re-space
   nothing: base margins are every layer's
   margins. Composer untouched. CI judge;
   no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design69: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered shorthand values, source order. */
static const char *const want[2] = {
  "0 0 var(--tc-space-3)", "0",
};
/* Selector bindings, base rules as staged. */
static const char *const base_rules[] = {
  "  .card h3 {\n"
    "    margin: 0 0 var(--tc-space-3);",
  "  .card .tc-room-header__title {\n"
    "    margin: 0;\n"
    "    color: var(--tc-text);",
  "  .m .tc-msg__body {"
    " margin-top: var(--tc-space-2); }",
  NULL,
};
/* No other side may be spaced on its own. */
static const char *const longhands[] = {
  "margin-right:", "margin-bottom:",
  "margin-left:", "margin-inline:",
  "margin-block:", "margin-inline-start:",
  "margin-inline-end:", "margin-block-start:",
  "margin-block-end:", NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast;
  int i = 0, arity[5] = {0, 0, 0, 0, 0};
  if (!f) { fprintf(stderr, "design69: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design69: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 2 shorthand + 1 longhand = 3; the
     fourth margin word is the header comment
     naming the design-23 body top margin. */
  check(count_of("margin:") == 2,
        "margin shorthand census drifted");
  check(count_of("margin-top:") == 1,
        "margin-top census drifted");
  check(count_of("margin") == 4,
        "margin family census drifted");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered shorthand values, all base: narrow,
     contrast, motion and forced re-space
     nothing, their look rides base margins. */
  p = css;
  while ((p = strstr(p, "margin:")) != NULL) {
    char value[64]; const char *end, *q;
    size_t len; int tokens = 1;
    p += 7;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "margin value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "margin value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    for (q = value; *q; q++) if (*q == ' ') tokens++;
    if (tokens >= 1 && tokens <= 4) arity[tokens]++;
    check(i < 2 && strcmp(value, want[i]) == 0,
          "margin source-order value drifted");
    check(!strstr(value, "px") && !strstr(value, "%") &&
          !strstr(value, "auto") && !strstr(value, " -") &&
          !strstr(value, "calc"),
          "margin must stay zero/spacing token only");
    check(p < narrow, "margin escaped base layer");
    i++; p = end + 1;
  }
  check(i == 2, "margin walk census drifted");
  check(arity[1] == 1 && arity[3] == 1 &&
        arity[2] == 0 && arity[4] == 0,
        "margin arity census drifted");
  check(count_of("margin: 0") == 2,
        "zero-led margin census drifted");
  for (i = 0; base_rules[i]; i++) {
    const char *hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base margin selector binding drifted");
  }
  for (i = 0; longhands[i]; i++)
    check(count_of(longhands[i]) == 0,
          "margin longhand entered the proof");
  /* Each margin-bearing rule is stated once;
     no conditional revisit re-spaces it. */
  check(count_of(".card h3 {") == 1,
        "card heading rule census drifted");
  check(count_of(".card .tc-room-header__title {") == 1,
        "room title rule census drifted");
  check(count_of(".m .tc-msg__body {") == 1,
        "message body rule census drifted");
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design69-ok");
  return 0;
}
