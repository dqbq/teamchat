/* PAGE proof font-weight/weight
   morphology guard (design-75, leader
   permission, opinion upgrade-lab, owner
   #1566 HELD): PROOF ONLY, no PAGE/staged
   edit, no live look change. Distinct
   from 73 (letter-spacing), 72 (gap),
   70 (line-height), 34 (typography band:
   weight range only), 28 (hierarchy
   weight order) and 53/54/55 (literal
   polarity/unit/precision): none bind
   the weight family as one morphology.
   It is 5 of 104 proof declarations, all
   base layer, in source order brand
   title 800, card h3 eyebrow 700, room
   title 750, active room 650, agent 700.
   The brand is heaviest, the active room
   lightest, 700 is the sole repeat and
   the room title sits between. Every
   value is a bare numeric 50-step, so
   emphasis is graded, never keyworded:
   no normal/bold, no var/calc, and no
   font shorthand or variation axis can
   reset weight behind the family. Body
   text carries no weight at all and
   inherits. Narrow, contrast, motion
   and forced layers re-weight nothing:
   narrow owner body shrinks size alone
   and rides the base weights. Composer
   untouched. CI judge; no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design75: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered weight values, source order. */
static const char *const want[5] = {
  "800", "700", "750", "650", "700",
};
/* Selector bindings, base rules as staged. */
static const char *const base_rules[] = {
  "  .tc-app-header__title {\n"
    "    font-size: var(--tc-font-size-xl);\n"
    "    font-weight: 800;",
  "    font-size: var(--tc-font-size-sm);\n"
    "    font-weight: 700;\n"
    "    letter-spacing: .12em;",
  "    font-size: calc(var(--tc-font-size-lg) + 1px);\n"
    "    font-weight: 750;",
  "    box-shadow: inset var(--tc-space-1) 0 0"
    " var(--tc-accent);\n"
    "    font-weight: 650;",
  "  .tc-msg__agent {\n"
    "    font-size: var(--tc-font-size-sm);\n"
    "    font-weight: 700;\n"
    "    letter-spacing: .02em;",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast, *hit;
  int i = 0, lightest = 1000, heaviest = 0, repeats = 0;
  if (!f) { fprintf(stderr, "design75: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design75: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 5 declarations, and no header
     comment spends the family name. */
  check(count_of("font-weight:") == 5,
        "font-weight census drifted");
  check(count_of("font-weight") == 5,
        "weight family census drifted");
  check(count_of("font-weight: 800;") == 1 &&
        count_of("font-weight: 700;") == 2 &&
        count_of("font-weight: 750;") == 1 &&
        count_of("font-weight: 650;") == 1,
        "weight step census drifted");
  /* No shorthand or axis resets weight. */
  check(!strstr(css, "font:") &&
        !strstr(css, "font-variation-settings") &&
        !strstr(css, "font-weight: normal") &&
        !strstr(css, "font-weight: bold"),
        "weight escaped its numeric family");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values: all base; narrow,
     contrast, motion and forced re-weight
     nothing, their look rides these. */
  p = css;
  while ((p = strstr(p, "font-weight:")) != NULL) {
    char value[64]; const char *end;
    size_t len; int weight;
    p += 12;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "weight value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "weight value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    weight = atoi(value);
    if (weight < lightest) lightest = weight;
    if (weight > heaviest) heaviest = weight;
    if (weight == 700) repeats++;
    check(i < 5 && strcmp(value, want[i]) == 0,
          "weight source-order value drifted");
    check(len == 3 && value[0] >= '6' && value[0] <= '8' &&
          (value[1] == '0' || value[1] == '5') &&
          value[2] == '0' && !strstr(value, "var") &&
          !strstr(value, "calc") && !strchr(value, ' '),
          "weight must stay one bare 50-step");
    check(p < narrow, "weight escaped its layer");
    i++; p = end + 1;
  }
  check(i == 5, "weight walk census drifted");
  check(lightest == 650 && heaviest == 800 && repeats == 2,
        "weight span/repeat walk census drifted");
  for (i = 0; base_rules[i]; i++) {
    hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base weight selector binding drifted");
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design75-ok");
  return 0;
}
