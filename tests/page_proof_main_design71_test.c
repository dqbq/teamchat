/* PAGE proof border-radius/corner morphology
   guard (design-71, leader permission, opinion
   upgrade-lab, owner #1566 HELD): PROOF ONLY,
   no PAGE/staged edit, no live look change.
   Distinct from 70 (line-height leading), 69
   (margin), 68 (padding), 33 (flat surfaces:
   radius count lg x2 / md x2 only), 26 (radius
   token scale values) and 49 (repeated
   declarations): none bind the corner family
   as one morphology. It is 4 of 104 proof
   declarations, all base layer, alternating
   lg/md/lg/md in source order: card lg, room
   md, message lg, item/order card md. Large
   corners belong to the two reading surfaces,
   medium to the two list rows; the shared
   item/order rule is the sole grouped spend.
   Every value is one bare radius token: the
   registry sm and pill steps are never spent,
   no px/%/calc corner, no elliptical slash
   pair, and no corner longhand can round one
   corner alone. Narrow, contrast, motion and
   forced layers re-radius nothing: narrow
   card/message re-pad and ride base corners.
   Composer untouched. CI judge; no local
   build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design71: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered corner values, source order. */
static const char *const want[4] = {
  "var(--tc-radius-lg)", "var(--tc-radius-md)",
  "var(--tc-radius-lg)", "var(--tc-radius-md)",
};
/* Selector bindings, base rules as staged. */
static const char *const base_rules[] = {
  "  .card {\n"
    "    background: var(--tc-surface);\n"
    "    border: 1px solid var(--tc-border);\n"
    "    border-radius: var(--tc-radius-lg);",
  "    border: 1px solid transparent;\n"
    "    border-radius: var(--tc-radius-md);\n"
    "    color: var(--tc-text);",
  "  .m {\n"
    "    max-width: min(72ch, 94%);\n"
    "    padding: var(--tc-space-3) var(--tc-space-4);\n"
    "    background: var(--tc-surface-raised);\n"
    "    border: 1px solid var(--tc-border);\n"
    "    border-radius: var(--tc-radius-lg);",
  "  .item, .tc-order-card {\n"
    "    padding: var(--tc-space-3) var(--tc-space-4);\n"
    "    border: 1px solid var(--tc-border);\n"
    "    border-radius: var(--tc-radius-md);",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast;
  int i = 0, lg = 0, md = 0;
  if (!f) { fprintf(stderr, "design71: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design71: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 4 declarations, and no header
     comment spends the family name. */
  check(count_of("border-radius:") == 4,
        "border-radius census drifted");
  check(count_of("radius:") == 4,
        "radius family census drifted");
  check(count_of("border-radius: var(--tc-radius-lg);") == 2 &&
        count_of("border-radius: var(--tc-radius-md);") == 2,
        "corner step census drifted");
  /* Registry steps the proof never spends, and
     no corner longhand rounds one corner. */
  check(count_of("--tc-radius-sm") == 0 &&
        count_of("--tc-radius-pill") == 0,
        "sm/pill radius steps must stay unspent");
  check(!strstr(css, "left-radius") &&
        !strstr(css, "right-radius") &&
        !strstr(css, "start-radius") &&
        !strstr(css, "end-radius"),
        "corner longhand escaped the shorthand");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values, all base: narrow, contrast,
     motion and forced re-radius nothing, their
     look rides the base corners. */
  p = css;
  while ((p = strstr(p, "border-radius:")) != NULL) {
    char value[64]; const char *end;
    size_t len;
    p += 14;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "corner value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "corner value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    if (strstr(value, "radius-lg")) lg++;
    if (strstr(value, "radius-md")) md++;
    check(i < 4 && strcmp(value, want[i]) == 0,
          "corner source-order value drifted");
    check(!strstr(value, "px") && !strstr(value, "%") &&
          !strstr(value, "calc") && !strchr(value, '/') &&
          !strchr(value, ' '),
          "corner must stay one bare radius token");
    check(p < narrow, "corner escaped base layer");
    i++; p = end + 1;
  }
  check(i == 4, "corner walk census drifted");
  check(lg == 2 && md == 2,
        "corner alternation census drifted");
  for (i = 0; base_rules[i]; i++) {
    const char *hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base corner selector binding drifted");
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design71-ok");
  return 0;
}
