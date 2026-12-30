/* PAGE proof font-size/type-size
   morphology guard (design-76, leader
   permission #3860, opinion #3866, owner
   #1566 HELD): PROOF ONLY, no PAGE/staged
   edit, no live look change. Distinct
   from 75 (font-weight), 73 (tracking),
   70 (leading), 34 (typography band:
   size count/form only), 28 (hierarchy
   size order) and 53/54/55 (literal
   polarity/unit/precision): none bind
   the size family as one morphology.
   It is 10 of 104 proof declarations,
   9 base and 1 narrow, in source order
   brand xl, header sub sm, card h3
   eyebrow sm, room title lg+1px, room
   md+1px, message md+1px, agent sm,
   id sm, owner body lg, then narrow
   owner body md+1px. The sm meta step
   is the sole quadruple, the md+1px
   reading step the sole triple; lg
   spends twice (room title nudged,
   owner body bare) and xl once, on
   the brand alone. Every value is a
   bare size token or that token plus
   exactly 1px in calc, so no raw px,
   %, em or rem size and no keyword
   size can open a new hierarchy level
   past the scale, and no font
   shorthand can reset size behind the
   family. Body text carries no size
   at all and inherits. Narrow holds
   the sole conditional spend, shrinking
   owner body lg to md+1px; contrast,
   motion and forced re-size nothing.
   Composer untouched. CI judge; no
   local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design76: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered size values, source order. */
static const char *const want[10] = {
  "var(--tc-font-size-xl)",
  "var(--tc-font-size-sm)",
  "var(--tc-font-size-sm)",
  "calc(var(--tc-font-size-lg) + 1px)",
  "calc(var(--tc-font-size-md) + 1px)",
  "calc(var(--tc-font-size-md) + 1px)",
  "var(--tc-font-size-sm)",
  "var(--tc-font-size-sm)",
  "var(--tc-font-size-lg)",
  "calc(var(--tc-font-size-md) + 1px)",
};
/* Selector bindings, rules as staged. */
static const char *const base_rules[] = {
  "  .tc-app-header__title {\n"
    "    font-size: var(--tc-font-size-xl);",
  "  .tc-app-header__sub {\n"
    "    color: var(--tc-text-muted);\n"
    "    font-size: var(--tc-font-size-sm);",
  "  .card h3 {\n"
    "    margin: 0 0 var(--tc-space-3);\n"
    "    color: var(--tc-text-muted);\n"
    "    font-size: var(--tc-font-size-sm);",
  "  .card .tc-room-header__title {\n"
    "    margin: 0;\n"
    "    color: var(--tc-text);\n"
    "    font-size: calc(var(--tc-font-size-lg) + 1px);",
  "    color: var(--tc-text);\n"
    "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
    "    transition: background-color",
  "    color: var(--tc-text);\n"
    "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
    "    line-height: 1.55;",
  "  .tc-msg__agent {\n"
    "    font-size: var(--tc-font-size-sm);",
  "  .tc-msg__id {\n"
    "    color: var(--tc-text-muted);\n"
    "    font-size: var(--tc-font-size-sm);",
  "  .tc-msg--owner .tc-msg__body {\n"
    "    font-size: var(--tc-font-size-lg);\n"
    "    line-height: 1.6;",
  NULL,
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast, *hit;
  int i = 0, pure = 0, nudged = 0;
  int sm = 0, md = 0, lg = 0, xl = 0;
  if (!f) { fprintf(stderr, "design76: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design76: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 10 declarations, each spending
     the family name once more in its token,
     and no header comment spends it. */
  check(count_of("font-size:") == 10,
        "font-size census drifted");
  check(count_of("font-size") == 20,
        "size family census drifted");
  check(count_of("font-size: var(--tc-font-size-xl);") == 1 &&
        count_of("font-size: var(--tc-font-size-sm);") == 4 &&
        count_of("font-size: var(--tc-font-size-lg);") == 1 &&
        count_of("calc(var(--tc-font-size-lg) + 1px);") == 1 &&
        count_of("calc(var(--tc-font-size-md) + 1px);") == 3,
        "size step census drifted");
  /* No shorthand resets size. */
  check(!strstr(css, "font:") &&
        !strstr(css, "font-size-adjust"),
        "size escaped its token family");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "proof media layer order drifted");
  /* Ordered values: 9 base, then the sole
     narrow shrink; contrast, motion and
     forced re-size nothing. */
  p = css;
  while ((p = strstr(p, "font-size:")) != NULL) {
    char value[64]; const char *end;
    size_t len;
    p += 10;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "size value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "size value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    if (strncmp(value, "calc(", 5) == 0) nudged++;
    else pure++;
    if (strstr(value, "-sm)")) sm++;
    if (strstr(value, "-md)")) md++;
    if (strstr(value, "-lg)")) lg++;
    if (strstr(value, "-xl)")) xl++;
    check(i < 10 && strcmp(value, want[i]) == 0,
          "size source-order value drifted");
    check(strstr(value, "--tc-font-size-") != NULL &&
          !strstr(value, "%") && !strstr(value, "em") &&
          !strstr(value, "rem") &&
          (strstr(value, "px") == NULL ||
           strstr(value, " + 1px)") != NULL),
          "size must stay token or token + 1px");
    check(i < 9 ? p < narrow
                : (p > narrow && p < contrast),
          "size escaped its layer");
    i++; p = end + 1;
  }
  check(i == 10, "size walk census drifted");
  check(pure == 6 && nudged == 4,
        "size pure/nudged walk census drifted");
  check(sm == 4 && md == 3 && lg == 2 && xl == 1,
        "size step walk census drifted");
  for (i = 0; base_rules[i]; i++) {
    hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base size selector binding drifted");
  }
  hit = strstr(css,
    "  .tc-msg--owner .tc-msg__body {\n"
    "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
    "  }");
  check(hit && hit > narrow && hit < contrast,
        "narrow size selector binding drifted");
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design76-ok");
  return 0;
}
