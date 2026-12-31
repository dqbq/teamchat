/* PAGE proof none/switch-off morphology
   guard (design-91, owner #1566 HELD):
   PROOF ONLY, no PAGE or staged edit,
   no live look change, no deploy.
   Distinct from 89 (forced system
   paint), 86 (scroll inset), 82 (ink),
   79 (case, which binds only the
   text-transform pair), 64 (transition
   family), 62 (shadow family), 50
   (value-form keyword census) and 47
   (conditional-revisit pairs, which
   counts 5 expanded switch-off pairs
   and never sees the base reset): none
   bind the none family as one ordered
   morphology. It is 4 of 104 proof
   declarations, in source order: the
   room title resets text-transform in
   base, the grouped room/message rule
   stills transition under reduced
   motion, and forced colours remove
   box-shadow from the grouped frames
   and then the active room. So none
   only ever quiets case, motion or
   elevation -- never paint, border,
   outline, layout or visibility -- and
   narrow and contrast spend none at
   all. Composer untouched. CI judge;
   no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design91: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* The four none rules, exactly as staged,
   in source order. */
static const char *const rules[4] = {
  "  .card .tc-room-header__title {\n"
  "    margin: 0;\n"
  "    color: var(--tc-text);\n"
  "    font-size: calc(var(--tc-font-size-lg) + 1px);\n"
  "    font-weight: 750;\n"
  "    letter-spacing: -.01em;\n"
  "    text-transform: none;\n"
  "  }",
  "  .room, .m { transition: none; }",
  "  header, .card, .m, .item, .tc-order-card {\n"
  "    border-color: CanvasText;\n"
  "    box-shadow: none;\n"
  "  }",
  "  .room.on {\n"
  "    outline: 2px solid Highlight;\n"
  "    outline-offset: -2px;\n"
  "    box-shadow: none;\n"
  "  }",
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *narrow, *motion, *forced;
  const char *prev, *hit;
  int i;
  if (!f) { fprintf(stderr, "design91: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design91: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: four none declarations, one
     case reset, one motion still and two
     shadow removals, and no other none
     anywhere in the proof, comment
     included. */
  check(count_of("none") == 4 &&
        count_of(": none;") == 4 &&
        count_of("text-transform: none;") == 1 &&
        count_of("transition: none;") == 1 &&
        count_of("box-shadow: none;") == 2,
        "none census drifted");
  /* No second switch-off route can quiet
     paint, frame, ring, layout or
     visibility instead. */
  check(!strstr(css, "background: none") &&
        !strstr(css, "border: none") &&
        !strstr(css, "outline: none") &&
        !strstr(css, "display: none") &&
        !strstr(css, "visibility: none") &&
        !strstr(css, "animation: none") &&
        !strstr(css, "text-decoration: none") &&
        !strstr(css, "list-style: none") &&
        !strstr(css, "pointer-events: none") &&
        !strstr(css, "user-select: none"),
        "none escaped its three properties");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  motion = strstr(css, "@media (prefers-reduced-motion: reduce)");
  forced = strstr(css, "@media (forced-colors: active)");
  check(narrow && motion && forced && narrow < motion &&
        motion < forced, "layer markers drifted");
  /* Layer binding: the case reset sits in
     base before narrow, the motion still
     between the motion and forced
     markers, and both shadow removals
     after forced, so narrow and contrast
     spend no none. */
  if (narrow && motion && forced) {
    hit = strstr(css, "text-transform: none;");
    check(hit && hit < narrow,
          "case reset must stay in base");
    hit = strstr(css, "transition: none;");
    check(hit && hit > motion && hit < forced,
          "motion still must stay in motion layer");
    hit = strstr(css, "box-shadow: none;");
    check(hit && hit > forced,
          "shadow removal spent outside forced");
    check(strstr(forced + 1, "@media") == NULL,
          "forced layer must stay last");
  }
  /* Selector, property and value binding in
     source order: room title, grouped
     room/message, grouped frames, active
     room. */
  prev = css;
  for (i = 0; i < 4; i++) {
    hit = prev ? strstr(prev, rules[i]) : NULL;
    check(hit != NULL, "none rule drifted");
    if (hit) prev = hit + strlen(rules[i]);
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design91-ok");
  return 0;
}
