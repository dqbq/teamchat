/* PAGE proof font-family / typeface
   morphology guard (design-81, leader
   permission #3963, opinion #3969,
   owner #1566 HELD): PROOF ONLY, no
   PAGE/staged edit, no live look
   change, no deploy. Distinct from
   80 (figures), 79 (case), 76
   (font-size), 75 (font-weight), 73
   (letter-spacing), 70 (line-height),
   34 (typography band: family value
   only), 51 (inheritance incidence)
   and 37/40/42 (property lists):
   none bind the font-family family
   as one morphology. It is 1 of 104
   proof declarations, base layer
   only, on body: var(--tc-font-sans)
   is the sole typeface spend, so the
   whole proof piece inherits one
   token sans face and no card, room,
   message or order text re-faces
   itself. No serif, monospace,
   cursive or fantasy generic, no
   system-ui or ui-* generic, no
   fallback stack and no @font-face
   can smuggle a second face past
   this one, and no font shorthand
   can hide a face behind the family.
   Narrow, contrast, motion and
   forced layers re-face nothing:
   their look rides this one base
   spend. Composer untouched. CI
   judge; no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design81: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered typeface values, source order. */
static const char *const want[1] = {
  "var(--tc-font-sans)",
};
/* Selector binding, base rule as staged. */
static const char *const base_rules[] = {
  "  body {\n"
    "    background: var(--tc-bg);\n"
    "    color: var(--tc-text);\n"
    "    font-family: var(--tc-font-sans);\n"
    "    line-height: 1.55;\n"
    "    letter-spacing: .005em;\n"
    "  }",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast, *hit;
  int i = 0, sans = 0;
  if (!f) { fprintf(stderr, "design81: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design81: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 1 declaration, and no header
     comment spends the family name. */
  check(count_of("font-family:") == 1,
        "font-family census drifted");
  check(count_of("font-family") == 1,
        "typeface family census drifted");
  check(count_of("font-family: var(--tc-font-sans);") == 1 &&
        count_of("--tc-font-sans") == 1,
        "typeface value census drifted");
  /* No other typeface route opens. */
  check(!strstr(css, "serif") &&
        !strstr(css, "monospace") &&
        !strstr(css, "cursive") &&
        !strstr(css, "fantasy") &&
        !strstr(css, "system-ui") &&
        !strstr(css, "ui-sans") &&
        !strstr(css, "ui-serif") &&
        !strstr(css, "ui-monospace") &&
        !strstr(css, "ui-rounded") &&
        !strstr(css, "@font-face") &&
        !strstr(css, "font:"),
        "typeface escaped its one-token family");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values: sole base spend; narrow,
     contrast, motion and forced re-face
     nothing, their look rides this one. */
  p = css;
  while ((p = strstr(p, "font-family:")) != NULL) {
    char value[64]; const char *end;
    size_t len;
    p += 12;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "typeface value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "typeface value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    if (strcmp(value, "var(--tc-font-sans)") == 0) sans++;
    check(i < 1 && strcmp(value, want[i]) == 0,
          "typeface source-order value drifted");
    check(!strchr(value, ' ') && !strchr(value, ',') &&
          !strchr(value, '"') && !strchr(value, '\''),
          "typeface must stay one bare token, no stack");
    check(p < narrow, "typeface escaped its layer");
    i++; p = end + 1;
  }
  check(i == 1, "typeface walk census drifted");
  check(sans == 1,
        "typeface sans walk census drifted");
  for (i = 0; base_rules[i]; i++) {
    hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base typeface selector binding drifted");
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design81-ok");
  return 0;
}
