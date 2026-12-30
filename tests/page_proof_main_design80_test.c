/* PAGE proof font-variant-numeric /
   numeric-figure morphology guard
   (design-80, leader permission #3940,
   opinion #3947/#3953, owner #1566
   HELD): PROOF ONLY, no PAGE/staged
   edit, no live look change, no
   deploy. Distinct from 79 (case), 76
   (font-size), 75 (font-weight), 73
   (letter-spacing), 34 (typography
   band: figure value only), 51
   (inheritance incidence) and 28
   (hierarchy meta): none bind the
   numeric-figure family as one
   morphology. It is 1 of 104 proof
   declarations, base layer only, on
   the message id: tabular-nums is the
   sole figure spend, so message ids
   keep equal-width digits and the
   meta line never jitters as ids
   grow, while every other number --
   room counts, times, order figures
   -- carries no figure variant at
   all and renders in the font's own
   figures. No ordinal, slashed-zero,
   lining, oldstyle or proportional
   figures and no diagonal or stacked
   fractions can re-figure text past
   this one, and no font-variant
   shorthand, font-feature-settings
   tnum or font shorthand can smuggle
   figures behind the family. Narrow,
   contrast, motion and forced layers
   re-figure nothing: their look rides
   this one base spend. Composer
   untouched. CI judge; no local
   build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design80: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered figure values, source order. */
static const char *const want[1] = {
  "tabular-nums",
};
/* Selector binding, base rule as staged. */
static const char *const base_rules[] = {
  "  .tc-msg__id {\n"
    "    color: var(--tc-text-muted);\n"
    "    font-size: var(--tc-font-size-sm);\n"
    "    font-variant-numeric: tabular-nums;\n"
    "  }",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast, *hit;
  int i = 0, tabular = 0;
  if (!f) { fprintf(stderr, "design80: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design80: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 1 declaration, and no header
     comment spends the family name. */
  check(count_of("font-variant-numeric:") == 1,
        "font-variant-numeric census drifted");
  check(count_of("font-variant") == 1,
        "figure family census drifted");
  check(count_of("font-variant-numeric: tabular-nums;") == 1 &&
        count_of("tabular-nums") == 1,
        "figure value census drifted");
  /* No other figure route opens. */
  check(!strstr(css, "ordinal") &&
        !strstr(css, "slashed-zero") &&
        !strstr(css, "lining-nums") &&
        !strstr(css, "oldstyle-nums") &&
        !strstr(css, "proportional-nums") &&
        !strstr(css, "diagonal-fractions") &&
        !strstr(css, "stacked-fractions") &&
        !strstr(css, "font-variant:") &&
        !strstr(css, "font-feature-settings") &&
        !strstr(css, "tnum") &&
        !strstr(css, "font:"),
        "figures escaped their one-value family");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values: sole base spend; narrow,
     contrast, motion and forced re-figure
     nothing, their look rides this one. */
  p = css;
  while ((p = strstr(p, "font-variant-numeric:")) != NULL) {
    char value[64]; const char *end;
    size_t len;
    p += 21;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "figure value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "figure value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    if (strcmp(value, "tabular-nums") == 0) tabular++;
    check(i < 1 && strcmp(value, want[i]) == 0,
          "figure source-order value drifted");
    check(!strchr(value, ' ') && !strstr(value, "var") &&
          !strstr(value, "calc"),
          "figure must stay one bare keyword");
    check(p < narrow, "figure escaped its layer");
    i++; p = end + 1;
  }
  check(i == 1, "figure walk census drifted");
  check(tabular == 1,
        "figure tabular walk census drifted");
  for (i = 0; base_rules[i]; i++) {
    hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base figure selector binding drifted");
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design80-ok");
  return 0;
}
