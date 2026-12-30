/* PAGE proof line-height/leading morphology
   guard (design-70, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 69 (margin outer spacing), 68
   (padding inset) and 34 (typography band:
   count and 1.15..1.6 range only): none bind
   the leading family as one morphology. It is
   5 of 104 proof declarations, all base
   layer: body 1.55, brand title 1.15, message
   card 1.55, owner body 1.6, item/order card
   1.5. The sole repeat is the 1.55 reading
   leading shared by body and message; display
   title is tightest, owner body loosest.
   Every value is a bare unitless multiplier,
   so leading scales with its font-size token:
   no px/em/% fixed leading, no var/calc, no
   normal keyword. Narrow, contrast, motion
   and forced layers re-lead nothing: narrow
   owner body shrinks size alone and rides the
   base 1.6. Composer untouched. CI judge;
   no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design70: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered leading values, source order. */
static const char *const want[5] = {
  "1.55", "1.15", "1.55", "1.6", "1.5",
};
/* Selector bindings, base rules as staged. */
static const char *const base_rules[] = {
  "  body {\n"
    "    background: var(--tc-bg);\n"
    "    color: var(--tc-text);\n"
    "    font-family: var(--tc-font-sans);\n"
    "    line-height: 1.55;",
  "  .tc-app-header__title {\n"
    "    font-size: var(--tc-font-size-xl);\n"
    "    font-weight: 800;\n"
    "    letter-spacing: -.02em;\n"
    "    line-height: 1.15;",
  "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
    "    line-height: 1.55;\n"
    "    transition: border-color var(--tc-motion-badge);",
  "  .tc-msg--owner .tc-msg__body {\n"
    "    font-size: var(--tc-font-size-lg);\n"
    "    line-height: 1.6;",
  "  .item, .tc-order-card {\n"
    "    padding: var(--tc-space-3) var(--tc-space-4);\n"
    "    border: 1px solid var(--tc-border);\n"
    "    border-radius: var(--tc-radius-md);\n"
    "    line-height: 1.5;",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast;
  int i = 0, two_dec = 0, one_dec = 0;
  if (!f) { fprintf(stderr, "design70: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design70: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 5 declarations, and no header
     comment spends the family name. */
  check(count_of("line-height:") == 5,
        "line-height census drifted");
  check(count_of("line-height") == 5,
        "line-height family census drifted");
  check(count_of("line-height: 1.55;") == 2,
        "reading leading repeat drifted");
  check(count_of("line-height: 1.15;") == 1 &&
        count_of("line-height: 1.6;") == 1 &&
        count_of("line-height: 1.5;") == 1,
        "sole leading census drifted");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values, all base: narrow, contrast,
     motion and forced re-lead nothing, their
     look rides the base multipliers. */
  p = css;
  while ((p = strstr(p, "line-height:")) != NULL) {
    char value[64]; const char *end, *dot;
    size_t len;
    p += 12;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "leading value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "leading value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    dot = strchr(value, '.');
    if (dot && strlen(dot + 1) == 2) two_dec++;
    if (dot && strlen(dot + 1) == 1) one_dec++;
    check(i < 5 && strcmp(value, want[i]) == 0,
          "leading source-order value drifted");
    check(!strstr(value, "px") && !strstr(value, "em") &&
          !strstr(value, "%") && !strstr(value, "var") &&
          !strstr(value, "calc") &&
          !strstr(value, "normal") && !strchr(value, ' '),
          "leading must stay bare unitless multiplier");
    check(p < narrow, "leading escaped base layer");
    i++; p = end + 1;
  }
  check(i == 5, "leading walk census drifted");
  check(two_dec == 3 && one_dec == 2,
        "leading precision census drifted");
  for (i = 0; base_rules[i]; i++) {
    const char *hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base leading selector binding drifted");
  }
  /* Narrow owner body resizes alone; it must
     not smuggle a second leading with it. */
  check(count_of(".tc-msg--owner .tc-msg__body {") == 2,
        "owner body rule census drifted");
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design70-ok");
  return 0;
}
