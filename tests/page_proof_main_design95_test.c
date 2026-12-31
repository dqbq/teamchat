/* PAGE proof 2px/two-pixel morphology
   guard (design-95, owner #1566 HELD):
   PROOF ONLY, no PAGE or staged edit,
   no live look change, no deploy.
   Distinct from 94 (solid line style,
   which binds the two 2px outline
   rings among ten solid lines but
   never an outline-offset), 92 (1px
   family, frames plus calc bumps),
   91 (none switch-off), 89 (forced
   system paint, which binds the
   forced Highlight ring but never
   its offset or the base pair) and
   63 (outline family, rings only):
   none bind 2px as one ordered
   morphology across ring width and
   ring offset together. It is 4 of
   104 proof declarations, two pairs
   in source order: the message
   focus ring in base (2px solid
   focus token, offset +2px outward)
   and the selected-room ring forced
   (2px solid Highlight, offset -2px
   inward). So two pixels is spent
   only to draw and place a focus
   ring -- never a border, rail,
   spacing, radius or type route --
   and narrow, contrast and motion
   spend no 2px at all; the sign of
   the offset flips exactly once,
   outward in base, inward forced.
   Composer untouched. CI judge; no
   local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design95: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* The four 2px sites, exactly as staged,
   in source order. */
static const char *const rules[4] = {
  "  .m:focus-within {\n"
  "    outline: 2px solid var(--tc-focus-ring);",
  "    outline: 2px solid var(--tc-focus-ring);\n"
  "    outline-offset: 2px;",
  "  .room.on {\n"
  "    outline: 2px solid Highlight;",
  "    outline: 2px solid Highlight;\n"
  "    outline-offset: -2px;",
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *narrow, *forced;
  const char *prev, *hit;
  int i;
  if (!f) { fprintf(stderr, "design95: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design95: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: four 2px declarations, two
     outline rings and two offsets, one
     offset outward and one inward, and
     no other 2px anywhere in the proof,
     comment included. */
  check(count_of("2px") == 4 &&
        count_of("outline: 2px solid") == 2 &&
        count_of("outline: 2px solid var(--tc-focus-ring);") == 1 &&
        count_of("outline: 2px solid Highlight;") == 1 &&
        count_of("outline-offset:") == 2 &&
        count_of("outline-offset: 2px;") == 1 &&
        count_of("outline-offset: -2px;") == 1 &&
        count_of("-2px") == 1,
        "2px census drifted");
  /* No longhand route redraws or moves
     a ring at another width or offset. */
  check(!strstr(css, "outline-width") &&
        !strstr(css, "border-width"),
        "2px escaped as sole ring width");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  forced = strstr(css, "@media (forced-colors: active)");
  check(narrow && forced && narrow < forced,
        "layer markers drifted");
  /* Layer binding: the base pair lands
     before narrow, and the first 2px
     from narrow onward is the forced
     selected-room ring, so narrow,
     contrast and motion spend none. */
  if (narrow && forced) {
    hit = strstr(css, "2px");
    check(hit && hit < narrow, "first 2px must stay in base");
    hit = strstr(narrow, "2px");
    check(hit && hit > forced,
          "2px spent in narrow, contrast or motion layer");
  }
  /* Selector-context binding in source
     order: message focus ring, its
     outward offset, forced selected
     room ring, its inward offset. The
     first pair must land before narrow,
     the second after forced. */
  prev = css;
  for (i = 0; i < 4; i++) {
    hit = prev ? strstr(prev, rules[i]) : NULL;
    check(hit != NULL, "2px rule drifted");
    if (hit && i < 2)
      check(narrow && hit < narrow,
            "base 2px site left base layer");
    if (hit && i >= 2)
      check(forced && hit > forced,
            "forced 2px site left forced layer");
    if (hit) prev = hit + strlen(rules[i]);
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design95-ok");
  return 0;
}
