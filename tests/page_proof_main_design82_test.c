/* PAGE proof color / foreground-ink
   morphology guard (design-82, leader
   permission #3981, opinion #3990,
   owner #1566 HELD): PROOF ONLY, no
   PAGE/staged edit, no live look
   change, no deploy. Distinct from
   81 (typeface), 80 (figures), 79
   (case), 76 (font-size), 75
   (font-weight), 73 (letter-spacing),
   70 (line-height), 67 (background
   paint), 32 (colour-token roles:
   which properties a token may paint,
   never the ordered ink spends) and
   37/40/42 (property lists): none
   bind the color family as one
   morphology. It is 8 of 104 proof
   declarations: 7 base, 1 contrast.
   Base ink is two tokens only --
   var(--tc-text) on body, room title,
   room and message, var(--tc-text-
   muted) on header sub, card heading
   and message id -- so hierarchy is
   full ink against quiet ink and no
   signal token ever becomes text.
   Contrast re-inks exactly the three
   muted selectors to full text as one
   grouped rule; narrow, motion and
   forced re-ink nothing, and forced
   system colours stay on border and
   outline rails, never foreground.
   No raw colour function, currentColor
   or transparent text can bypass the
   two-token ink. Composer untouched.
   CI judge; no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design82: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* Exact ordered ink values, source order:
   7 base spends, then the contrast one. */
static const char *const want[8] = {
  "var(--tc-text)", "var(--tc-text-muted)",
  "var(--tc-text-muted)", "var(--tc-text)",
  "var(--tc-text)", "var(--tc-text)",
  "var(--tc-text-muted)", "var(--tc-text)",
};
/* Selector bindings, rules as staged. */
static const char *const base_rules[] = {
  "  body {\n"
    "    background: var(--tc-bg);\n"
    "    color: var(--tc-text);",
  "  .tc-app-header__sub {\n"
    "    color: var(--tc-text-muted);",
  "  .card h3 {\n"
    "    margin: 0 0 var(--tc-space-3);\n"
    "    color: var(--tc-text-muted);",
  "  .card .tc-room-header__title {\n"
    "    margin: 0;\n"
    "    color: var(--tc-text);",
  "    border-radius: var(--tc-radius-md);\n"
    "    color: var(--tc-text);\n"
    "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
    "    transition: background-color",
  "    border-radius: var(--tc-radius-lg);\n"
    "    color: var(--tc-text);\n"
    "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
    "    line-height: 1.55;",
  "  .tc-msg__id {\n"
    "    color: var(--tc-text-muted);",
  NULL,
};
static const char contrast_rule[] =
  "  .card h3, .tc-app-header__sub, .tc-msg__id {\n"
  "    color: var(--tc-text);\n"
  "  }";
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *p, *narrow, *contrast;
  const char *motion, *forced, *hit;
  int i = 0, full = 0, muted = 0;
  if (!f) { fprintf(stderr, "design82: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design82: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: 8 foreground spends at rule
     indent; border/outline colour spends
     are other families, never counted. */
  check(count_of("\n    color:") == 8,
        "color census drifted");
  check(count_of("color: var(--tc-text);") == 5 &&
        count_of("color: var(--tc-text-muted);") == 3,
        "ink token census drifted");
  /* No other foreground route opens: no
     signal ink, raw function or keyword. */
  check(!strstr(css, "    color: var(--tc-accent)") &&
        !strstr(css, "    color: var(--tc-owner") &&
        !strstr(css, "    color: var(--tc-order") &&
        !strstr(css, "    color: var(--tc-focus") &&
        !strstr(css, "    color: CanvasText") &&
        !strstr(css, "    color: Highlight") &&
        !strstr(css, "currentColor") &&
        !strstr(css, "color-mix(") &&
        !strstr(css, "rgb(") && !strstr(css, "hsl(") &&
        !strstr(css, "    color: transparent"),
        "foreground escaped its two-token ink");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  motion = strstr(css, "@media (prefers-reduced-motion: reduce)");
  forced = strstr(css, "@media (forced-colors: active)");
  check(narrow && contrast && motion && forced &&
        narrow < contrast && contrast < motion &&
        motion < forced,
        "proof media layer order drifted");
  /* Ordered values: 7 base, then contrast;
     narrow, motion and forced re-ink none. */
  p = css;
  while ((p = strstr(p, "\n    color:")) != NULL) {
    char value[64]; const char *end;
    size_t len;
    p += 11;
    while (*p == ' ') p++;
    end = strchr(p, ';');
    check(end != NULL, "ink value unterminated");
    if (!end) break;
    len = (size_t)(end - p);
    check(len < sizeof value, "ink value too long");
    if (len >= sizeof value) break;
    memcpy(value, p, len); value[len] = '\0';
    if (strcmp(value, "var(--tc-text)") == 0) full++;
    if (strcmp(value, "var(--tc-text-muted)") == 0) muted++;
    check(i < 8 && strcmp(value, want[i]) == 0,
          "ink source-order value drifted");
    check(!strchr(value, ' ') && !strchr(value, ','),
          "ink must stay one bare token");
    check(i < 7 ? p < narrow
                : (p > contrast && p < motion),
          "ink escaped its layer");
    i++; p = end + 1;
  }
  check(i == 8, "ink walk census drifted");
  check(full == 5 && muted == 3,
        "ink walk token census drifted");
  for (i = 0; base_rules[i]; i++) {
    hit = strstr(css, base_rules[i]);
    check(hit && hit < narrow,
          "base ink selector binding drifted");
  }
  hit = strstr(css, contrast_rule);
  check(hit && hit > contrast && hit < motion,
        "contrast ink selector binding drifted");
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design82-ok");
  return 0;
}
