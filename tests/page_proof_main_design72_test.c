/* PAGE proof gap/gutter morphology guard
   (design-72, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 71 (border-radius corners),
   70 (line-height), 69 (margin), 68 (padding),
   66 (grid tracks/alignment), 60 (spacing-scale
   census: gap 3 refs only), 49 (gap space-3
   repeat count) and 27 (main grid mirror):
   none bind the gap family as one morphology.
   It is 3 of 104 proof declarations in source
   order space-4/space-3/space-3: base main
   gutter space-4 between sidebar, log column
   and rail; base #log space-3 between message
   cards; narrow main re-gaps to space-3 as the
   columns stack, the sole conditional spend.
   Every value is one bare space token: no
   two-value row/column pair, no px/%/calc
   gutter, and no row-gap/column-gap longhand
   can split the axes. Contrast, motion and
   forced layers re-gap nothing: their look
   rides the base/narrow gutters. Composer
   untouched. CI judge; no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design72: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered gutter values, source order. */
static const char *const want[3] = {
  "var(--tc-space-4)", "var(--tc-space-3)",
  "var(--tc-space-3)",
};
/* Selector bindings, rules as staged. */
static const char *const base_rules[] = {
  "  main {\n"
    "    grid-template-columns: var(--tc-sidebar-w) "
    "minmax(0, 1fr) 300px;\n"
    "    gap: var(--tc-space-4);",
  "  #log {\n"
    "    gap: var(--tc-space-3);\n"
    "    padding: var(--tc-space-1);",
  NULL,
};
static const char *const narrow_rule =
  "  main {\n"
  "    grid-template-columns: minmax(0, 1fr);\n"
  "    gap: var(--tc-space-3);\n"
  "    padding: var(--tc-space-3);\n"
  "  }";
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast, *hit;
  int i = 0, s4 = 0, s3 = 0;
  if (!f) { fprintf(stderr, "design72: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design72: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 3 declarations, and no header
     comment spends the family name. */
  check(count_of("gap:") == 3,
        "gap census drifted");
  check(count_of("gap") == 3,
        "gap family census drifted");
  check(count_of("gap: var(--tc-space-4);") == 1 &&
        count_of("gap: var(--tc-space-3);") == 2,
        "gutter step census drifted");
  /* No axis longhand splits the shorthand. */
  check(!strstr(css, "row-gap") &&
        !strstr(css, "column-gap"),
        "gap longhand escaped the shorthand");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values: two base, one narrow;
     contrast, motion and forced re-gap
     nothing, their look rides these gutters. */
  p = css;
  while ((p = strstr(p, "gap:")) != NULL) {
    char value[64]; const char *end;
    size_t len;
    p += 4;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "gutter value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "gutter value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    if (strstr(value, "space-4")) s4++;
    if (strstr(value, "space-3")) s3++;
    check(i < 3 && strcmp(value, want[i]) == 0,
          "gutter source-order value drifted");
    check(!strstr(value, "px") && !strstr(value, "%") &&
          !strstr(value, "calc") && !strchr(value, ' '),
          "gutter must stay one bare space token");
    check(i < 2 ? p < narrow
                : (p > narrow && p < contrast),
          "gutter escaped its layer");
    i++; p = end + 1;
  }
  check(i == 3, "gutter walk census drifted");
  check(s4 == 1 && s3 == 2,
        "gutter step walk census drifted");
  for (i = 0; base_rules[i]; i++) {
    hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base gutter selector binding drifted");
  }
  hit = strstr(css, narrow_rule);
  check(hit && hit > narrow && hit < contrast,
        "narrow gutter selector binding drifted");
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design72-ok");
  return 0;
}
