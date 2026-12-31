/* PAGE proof 1px/one-pixel morphology
   guard (design-92, owner #1566 HELD):
   PROOF ONLY, no PAGE or staged edit,
   no live look change, no deploy.
   Distinct from 91 (none switch-off),
   89 (forced system paint), 76
   (font-size family, which binds the
   four calc bumps but never a frame),
   61 (border triples, which binds the
   five hairline frames but never a
   calc), 54 (unit census, which counts
   nine 1px but binds no ordered sites)
   and 38/50 (literal and value-form
   censuses): none bind the 1px family
   as one ordered morphology. It is 9
   of 104 proof declarations, frame and
   type interleaved in source order:
   five 1px solid hairlines (header
   rule, card, resting room, message,
   grouped item/order) and four calc
   token + 1px type bumps (room title
   lg, room, message and narrow owner
   body md). So 1px only ever draws a
   hairline or nudges type one step --
   never spacing, radius, outline or
   sizing -- and contrast, motion and
   forced spend no 1px at all.
   Composer untouched. CI judge; no
   local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design92: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* The nine 1px sites, exactly as staged,
   in source order. */
static const char *const rules[9] = {
  "    background: var(--tc-surface);\n"
  "    border-bottom: 1px solid var(--tc-border);",
  "  .card {\n"
  "    background: var(--tc-surface);\n"
  "    border: 1px solid var(--tc-border);",
  "    color: var(--tc-text);\n"
  "    font-size: calc(var(--tc-font-size-lg) + 1px);",
  "    padding: var(--tc-space-3);\n"
  "    border: 1px solid transparent;",
  "    color: var(--tc-text);\n"
  "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
  "    transition: background-color",
  "    background: var(--tc-surface-raised);\n"
  "    border: 1px solid var(--tc-border);",
  "    color: var(--tc-text);\n"
  "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
  "    line-height: 1.55;",
  "    padding: var(--tc-space-3) var(--tc-space-4);\n"
  "    border: 1px solid var(--tc-border);",
  "  .tc-msg--owner .tc-msg__body {\n"
  "    font-size: calc(var(--tc-font-size-md) + 1px);\n"
  "  }",
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *narrow, *contrast;
  const char *prev, *hit;
  int i;
  if (!f) { fprintf(stderr, "design92: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design92: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: nine 1px, five hairline
     frames and four calc type bumps,
     and no other 1px anywhere in the
     proof, comment included. */
  check(count_of("1px") == 9 &&
        count_of(" 1px solid") == 5 &&
        count_of("border-bottom: 1px solid") == 1 &&
        count_of("border: 1px solid var(--tc-border);") == 3 &&
        count_of("border: 1px solid transparent;") == 1 &&
        count_of(" + 1px)") == 4 &&
        count_of("calc(var(--tc-font-size-lg) + 1px)") == 1 &&
        count_of("calc(var(--tc-font-size-md) + 1px)") == 3,
        "1px census drifted");
  /* No second 1px route can spend the
     pixel on spacing, corner, ring or
     sizing instead. */
  check(!strstr(css, "padding: 1px") &&
        !strstr(css, "margin: 1px") &&
        !strstr(css, "gap: 1px") &&
        !strstr(css, "border-radius: 1px") &&
        !strstr(css, "outline: 1px") &&
        !strstr(css, "width: 1px") &&
        !strstr(css, "height: 1px") &&
        !strstr(css, "top: 1px") &&
        !strstr(css, "letter-spacing: 1px") &&
        !strstr(css, "1.0px"),
        "1px escaped frame and type");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  check(narrow && contrast && narrow < contrast,
        "layer markers drifted");
  /* Layer binding: eight sites in base,
     the narrow owner-body bump between
     narrow and contrast, and no 1px
     from contrast onward, so contrast,
     motion and forced spend none. */
  if (narrow && contrast) {
    hit = strstr(css, "1px");
    check(hit && hit < narrow, "first 1px must stay in base");
    check(strstr(contrast, "1px") == NULL,
          "1px spent in contrast or later layer");
  }
  /* Selector-context binding in source
     order: header, card, room title,
     room frame, room type, message
     frame, message type, grouped item,
     narrow owner body. The first eight
     must land before narrow. */
  prev = css;
  for (i = 0; i < 9; i++) {
    hit = prev ? strstr(prev, rules[i]) : NULL;
    check(hit != NULL, "1px rule drifted");
    if (hit && i < 8)
      check(narrow && hit < narrow,
            "base 1px site left base layer");
    if (hit && i == 8)
      check(narrow && contrast && hit > narrow &&
            hit < contrast,
            "narrow 1px site left narrow layer");
    if (hit) prev = hit + strlen(rules[i]);
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design92-ok");
  return 0;
}
