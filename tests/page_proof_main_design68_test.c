/* PAGE proof padding/inset morphology guard
   (design-68, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 67 (background paint), 60
   (spacing-scale steps), 52 (shorthand arity)
   and 49 (repeats): none bind the padding
   declarations as one morphology. Padding is
   the largest family in the proof, 11 of 104
   declarations: 7 base (header, main, card,
   room, log, message, item/order) and 4
   narrow (header, main, card, message), none
   in contrast, motion or forced layers.
   Every value is spacing tokens only, arity
   1x6 / 2x4 / 3x1, sole three-token value is
   base main, narrow only tightens (header
   inline 6 -> 4, main to one space-3, card
   4 -> 3, message drops inline space-4).
   No padding longhand, so no side can be
   re-inset alone under the owner while the
   spacing guards stay green; the one
   scroll-padding-block on #log is a scroll
   inset, not box padding. Composer
   untouched. CI judge; no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design68: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered padding values, source order. */
static const char *const want[11] = {
  "var(--tc-space-3) var(--tc-space-6)",
  "var(--tc-space-4) var(--tc-space-6) var(--tc-space-6)",
  "var(--tc-space-4)", "var(--tc-space-3)",
  "var(--tc-space-1)",
  "var(--tc-space-3) var(--tc-space-4)",
  "var(--tc-space-3) var(--tc-space-4)",
  "var(--tc-space-3) var(--tc-space-4)",
  "var(--tc-space-3)", "var(--tc-space-3)",
  "var(--tc-space-3)",
};
/* Selector bindings, base rules as staged. */
static const char *const base_rules[] = {
  "  header {\n    position: sticky;",
  "    padding: var(--tc-space-3) var(--tc-space-6);",
  "    padding: var(--tc-space-4) var(--tc-space-6)"
    " var(--tc-space-6);",
  "  .card {\n    background: var(--tc-surface);",
  "    border-radius: var(--tc-radius-lg);\n"
    "    padding: var(--tc-space-4);",
  "    padding: var(--tc-space-3);\n"
    "    border: 1px solid transparent;",
  "  #log {\n    gap: var(--tc-space-3);\n"
    "    padding: var(--tc-space-1);\n"
    "    scroll-padding-block: var(--tc-space-4);",
  "    padding: var(--tc-space-3) var(--tc-space-4);\n"
    "    background: var(--tc-surface-raised);",
  "  .item, .tc-order-card {\n"
    "    padding: var(--tc-space-3) var(--tc-space-4);",
  NULL,
};
/* Narrow tightenings, verbatim staged rules. */
static const char *const narrow_rules[] = {
  "  header { padding: var(--tc-space-3)"
    " var(--tc-space-4); }",
  "    padding: var(--tc-space-3);\n  }\n"
    "  .card { padding: var(--tc-space-3); }",
  "  .m { max-width: 100%;"
    " padding: var(--tc-space-3); }",
  NULL,
};
/* No side may be re-inset on its own. */
static const char *const longhands[] = {
  "\n    padding-top:", "\n    padding-right:",
  "\n    padding-bottom:", "\n    padding-left:",
  "\n    padding-inline:", "\n    padding-block:",
  "\n    padding-inline-start:",
  "\n    padding-inline-end:",
  "\n    padding-block-start:",
  "\n    padding-block-end:",
  " padding-top:", " padding-right:",
  " padding-bottom:", " padding-left:",
  " padding-inline:", " padding-block:",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast;
  int i = 0, arity[4] = {0, 0, 0, 0};
  if (!f) { fprintf(stderr, "design68: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design68: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 11 box paddings; the scroll inset
     is named once and is not one of them. */
  check(count_of("padding:") == 11,
        "padding declaration census drifted");
  check(count_of("scroll-padding-block:") == 1,
        "scroll-padding-block must stay the log inset");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values, per-layer census 7/4/0:
     contrast, motion and forced re-inset
     nothing; their look rides base insets. */
  p = css;
  while ((p = strstr(p, "padding:")) != NULL) {
    char value[96]; const char *end, *q;
    size_t len; int tokens = 1;
    p += 8;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "padding value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "padding value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    for (q = value; *q; q++) if (*q == ' ') tokens++;
    if (tokens >= 1 && tokens <= 3) arity[tokens]++;
    check(i < 11 && strcmp(value, want[i]) == 0,
          "padding source-order value drifted");
    check(!strstr(value, "px") && !strstr(value, "%"),
          "padding must stay spacing tokens only");
    if (i < 7) check(p < narrow, "base padding escaped base");
    else check(p > narrow && p < contrast,
               "narrow padding escaped narrow layer");
    i++; p = end + 1;
  }
  check(i == 11, "padding walk census drifted");
  check(arity[1] == 6 && arity[2] == 4 && arity[3] == 1,
        "padding arity census drifted");
  check(count_of("padding: var(--tc-space-3);") == 4,
        "space-3-only padding census drifted");
  check(count_of("padding: var(--tc-space-3)"
                 " var(--tc-space-4);") == 3,
        "space-3/4 padding census drifted");
  for (i = 0; base_rules[i]; i++)
    check(strstr(css, base_rules[i]) != NULL,
          "base padding selector binding drifted");
  for (i = 0; narrow_rules[i]; i++) {
    const char *hit = strstr(css, narrow_rules[i]);
    check(hit && hit > narrow && hit < contrast,
          "narrow padding tightening drifted");
  }
  for (i = 0; longhands[i]; i++)
    check(strstr(css, longhands[i]) == NULL,
          "padding longhand entered the proof");
  /* Room, log, item/order are not re-padded
     narrow: base inset is the narrow inset. */
  check(count_of(".room {") == 1, "room rule census drifted");
  check(count_of("#log {") == 1, "log rule census drifted");
  check(count_of("\n  .item, .tc-order-card {\n") == 1,
        "item/order rule census drifted");
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design68-ok");
  return 0;
}
