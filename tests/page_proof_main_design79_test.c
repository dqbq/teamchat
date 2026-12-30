/* PAGE proof text-transform/case
   morphology guard (design-79, leader
   permission, opinion upgrade-lab, owner
   #1566 HELD): PROOF ONLY, no PAGE/staged
   edit, no live look change. Distinct
   from 76 (font-size), 75 (font-weight),
   73 (letter-spacing), 34 (typography
   band: case values only) and 28
   (hierarchy eyebrow): none bind the
   case family as one morphology. It is
   2 of 104 proof declarations, both
   base layer, in source order card h3
   eyebrow uppercase, then room title
   none. The eyebrow is the sole shouted
   label and the room title the sole
   explicit reset, so a room name keeps
   its author's casing while the card
   label above it never does. Every
   other label and body carries no case
   at all and renders as written: no
   capitalize, lowercase, full-width or
   full-size-kana can re-case text past
   these two, and no font-variant-caps
   or font shorthand can smuggle casing
   behind the family. Narrow, contrast,
   motion and forced layers re-case
   nothing: their look rides these two
   base spends. Composer untouched.
   CI judge; no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design79: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered case values, source order. */
static const char *const want[2] = {
  "uppercase", "none",
};
/* Selector bindings, base rules as staged. */
static const char *const base_rules[] = {
  "  .card h3 {\n"
    "    margin: 0 0 var(--tc-space-3);\n"
    "    color: var(--tc-text-muted);\n"
    "    font-size: var(--tc-font-size-sm);\n"
    "    font-weight: 700;\n"
    "    letter-spacing: .12em;\n"
    "    text-transform: uppercase;\n"
    "  }",
  "  .card .tc-room-header__title {\n"
    "    margin: 0;\n"
    "    color: var(--tc-text);\n"
    "    font-size: calc(var(--tc-font-size-lg) + 1px);\n"
    "    font-weight: 750;\n"
    "    letter-spacing: -.01em;\n"
    "    text-transform: none;\n"
    "  }",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast, *hit;
  int i = 0, shouted = 0, resets = 0;
  if (!f) { fprintf(stderr, "design79: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design79: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 2 declarations, and no header
     comment spends the family name. */
  check(count_of("text-transform:") == 2,
        "text-transform census drifted");
  check(count_of("text-transform") == 2,
        "case family census drifted");
  check(count_of("text-transform: uppercase;") == 1 &&
        count_of("text-transform: none;") == 1,
        "case value census drifted");
  /* No other casing route opens. */
  check(!strstr(css, "capitalize") &&
        !strstr(css, "lowercase") &&
        !strstr(css, "full-width") &&
        !strstr(css, "full-size-kana") &&
        !strstr(css, "font-variant-caps") &&
        !strstr(css, "font:"),
        "case escaped its two-value family");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values: both base; narrow,
     contrast, motion and forced re-case
     nothing, their look rides these. */
  p = css;
  while ((p = strstr(p, "text-transform:")) != NULL) {
    char value[64]; const char *end;
    size_t len;
    p += 15;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "case value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "case value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    if (strcmp(value, "uppercase") == 0) shouted++;
    if (strcmp(value, "none") == 0) resets++;
    check(i < 2 && strcmp(value, want[i]) == 0,
          "case source-order value drifted");
    check(!strchr(value, ' ') && !strstr(value, "var") &&
          !strstr(value, "calc"),
          "case must stay one bare keyword");
    check(p < narrow, "case escaped its layer");
    i++; p = end + 1;
  }
  check(i == 2, "case walk census drifted");
  check(shouted == 1 && resets == 1,
        "case shout/reset walk census drifted");
  for (i = 0; base_rules[i]; i++) {
    hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base case selector binding drifted");
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design79-ok");
  return 0;
}
