/* PAGE proof letter-spacing/tracking
   morphology guard (design-73, leader
   permission, opinion upgrade-lab, owner
   #1566 HELD): PROOF ONLY, no PAGE/staged
   edit, no live look change. Distinct
   from 72 (gap/gutter), 71 (radius), 70
   (line-height), 34 (typography band:
   tracking range only), 28 (hierarchy
   tracking order) and 53/54/55 (literal
   polarity/unit/precision): none bind
   the tracking family as one morphology.
   It is 5 of 104 proof declarations, all
   base layer, in source order body
   .005em, brand title -.02em, card h3
   .12em, room title -.01em, agent .02em.
   Three loosen, two tighten; the eyebrow
   h3 is widest, the brand title tightest,
   body barely loosened. Every value is a
   bare em literal, so tracking scales
   with its font-size token: no px/%/rem,
   no var/calc, no normal keyword, and no
   word-spacing can split word gaps from
   letter gaps. Narrow, contrast, motion
   and forced layers re-track nothing:
   narrow owner body shrinks size alone
   and rides the base tracking. Composer
   untouched. CI judge; no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design73: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered tracking values, source order. */
static const char *const want[5] = {
  ".005em", "-.02em", ".12em", "-.01em", ".02em",
};
/* Selector bindings, base rules as staged. */
static const char *const base_rules[] = {
  "  body {\n"
    "    background: var(--tc-bg);\n"
    "    color: var(--tc-text);\n"
    "    font-family: var(--tc-font-sans);\n"
    "    line-height: 1.55;\n"
    "    letter-spacing: .005em;",
  "    font-weight: 800;\n"
    "    letter-spacing: -.02em;\n"
    "    line-height: 1.15;",
  "    font-weight: 700;\n"
    "    letter-spacing: .12em;\n"
    "    text-transform: uppercase;",
  "    font-weight: 750;\n"
    "    letter-spacing: -.01em;\n"
    "    text-transform: none;",
  "  .tc-msg__agent {\n"
    "    font-size: var(--tc-font-size-sm);\n"
    "    font-weight: 700;\n"
    "    letter-spacing: .02em;",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast, *hit;
  int i = 0, pos = 0, neg = 0;
  if (!f) { fprintf(stderr, "design73: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design73: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 5 declarations, and no header
     comment spends the family name. */
  check(count_of("letter-spacing:") == 5,
        "letter-spacing census drifted");
  check(count_of("letter-spacing") == 5,
        "tracking family census drifted");
  check(count_of("letter-spacing: .005em;") == 1 &&
        count_of("letter-spacing: -.02em;") == 1 &&
        count_of("letter-spacing: .12em;") == 1 &&
        count_of("letter-spacing: -.01em;") == 1 &&
        count_of("letter-spacing: .02em;") == 1,
        "tracking step census drifted");
  /* No word gap splits from letter gap. */
  check(!strstr(css, "word-spacing"),
        "word-spacing escaped the tracking");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values: all base; narrow,
     contrast, motion and forced re-track
     nothing, their look rides these. */
  p = css;
  while ((p = strstr(p, "letter-spacing:")) != NULL) {
    char value[64]; const char *end;
    size_t len;
    p += 15;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "tracking value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "tracking value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    if (value[0] == '-') neg++; else pos++;
    check(i < 5 && strcmp(value, want[i]) == 0,
          "tracking source-order value drifted");
    check(len > 2 && strcmp(value + len - 2, "em") == 0 &&
          !strstr(value, "px") && !strstr(value, "%") &&
          !strstr(value, "rem") && !strstr(value, "var") &&
          !strstr(value, "calc") && !strchr(value, ' ') &&
          strcmp(value, "normal") != 0,
          "tracking must stay one bare em literal");
    check(p < narrow, "tracking escaped its layer");
    i++; p = end + 1;
  }
  check(i == 5, "tracking walk census drifted");
  check(pos == 3 && neg == 2,
        "tracking sign walk census drifted");
  for (i = 0; base_rules[i]; i++) {
    hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base tracking selector binding drifted");
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design73-ok");
  return 0;
}
