/* PAGE proof solid/line-style morphology
   guard (design-94, owner #1566 HELD):
   PROOF ONLY, no PAGE or staged edit,
   no live look change, no deploy.
   Distinct from 92 (1px family, which
   binds five of these hairlines plus
   four calc type bumps but never a
   rail or an outline), 91 (none
   switch-off), 89 (forced system
   paint), 63 (outline family, which
   binds the two 2px rings but never
   a border) and 61 (border triples,
   which binds the eight border/rail
   triples but never an outline):
   none bind solid as one ordered
   morphology across every line the
   proof draws. It is 10 of 104 proof
   declarations, frame, ring and rail
   interleaved in source order: five
   1px hairline frames (header rule,
   card, resting room, message,
   grouped item/order), two 2px
   outline rings (message focus in
   base, selected room forced) and
   three inline-start rails (owner
   and order at the space-1 token,
   order card at 3px). So solid is
   the only line style the proof ever
   spends -- never dashed, dotted,
   double or a style longhand -- and
   narrow, contrast and motion draw
   no new solid line at all; forced
   redraws exactly one, the selected
   room ring in Highlight.
   Composer untouched. CI judge; no
   local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design94: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* The ten solid sites, exactly as staged,
   in source order. */
static const char *const rules[10] = {
  "    background: var(--tc-surface);\n"
  "    border-bottom: 1px solid var(--tc-border);",
  "  .card {\n"
  "    background: var(--tc-surface);\n"
  "    border: 1px solid var(--tc-border);",
  "    padding: var(--tc-space-3);\n"
  "    border: 1px solid transparent;",
  "    background: var(--tc-surface-raised);\n"
  "    border: 1px solid var(--tc-border);",
  "  .m:focus-within {\n"
  "    outline: 2px solid var(--tc-focus-ring);",
  "    background: var(--tc-surface);\n"
  "    border-inline-start: var(--tc-space-1)"
  " solid var(--tc-owner-accent);",
  "  .tc-msg--order {\n"
  "    border-inline-start: var(--tc-space-1)"
  " solid var(--tc-order-accent);",
  "    padding: var(--tc-space-3) var(--tc-space-4);\n"
  "    border: 1px solid var(--tc-border);",
  "  .tc-order-card {\n"
  "    border-inline-start: 3px solid"
  " var(--tc-order-accent);",
  "  .room.on {\n"
  "    outline: 2px solid Highlight;",
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *narrow, *forced;
  const char *prev, *hit;
  int i;
  if (!f) { fprintf(stderr, "design94: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design94: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: ten solid lines, five 1px
     hairline frames, three inline-start
     rails and two 2px outline rings,
     eight painted from a token, one
     transparent, one Highlight, and no
     other solid anywhere in the proof,
     comment included. */
  check(count_of("solid") == 10 &&
        count_of(" 1px solid") == 5 &&
        count_of("border-bottom: 1px solid") == 1 &&
        count_of("border: 1px solid var(--tc-border);") == 3 &&
        count_of("border: 1px solid transparent;") == 1 &&
        count_of("border-inline-start:") == 3 &&
        count_of("border-inline-start: var(--tc-space-1)"
                 " solid") == 2 &&
        count_of("border-inline-start: 3px solid") == 1 &&
        count_of("outline: 2px solid") == 2 &&
        count_of(" solid var(--tc-") == 8 &&
        count_of(" solid Highlight;") == 1,
        "solid census drifted");
  /* No second line style can spend a
     frame, rail or ring instead, and
     no style longhand restyles one. */
  check(!strstr(css, " dashed") &&
        !strstr(css, " dotted") &&
        !strstr(css, " double") &&
        !strstr(css, " groove") &&
        !strstr(css, " ridge") &&
        !strstr(css, " outset") &&
        !strstr(css, "border-style") &&
        !strstr(css, "outline-style"),
        "solid escaped as sole line style");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  forced = strstr(css, "@media (forced-colors: active)");
  check(narrow && forced && narrow < forced,
        "layer markers drifted");
  /* Layer binding: nine sites in base,
     and the first solid from narrow
     onward is the forced selected-room
     ring, so narrow, contrast and
     motion draw no new solid line. */
  if (narrow && forced) {
    hit = strstr(css, "solid");
    check(hit && hit < narrow, "first solid must stay in base");
    hit = strstr(narrow, "solid");
    check(hit && hit > forced,
          "solid drawn in narrow, contrast or motion layer");
  }
  /* Selector-context binding in source
     order: header, card, resting room,
     message, focus ring, owner rail,
     order rail, grouped item, order
     card rail, forced selected room.
     The first nine must land before
     narrow, the last after forced. */
  prev = css;
  for (i = 0; i < 10; i++) {
    hit = prev ? strstr(prev, rules[i]) : NULL;
    check(hit != NULL, "solid rule drifted");
    if (hit && i < 9)
      check(narrow && hit < narrow,
            "base solid site left base layer");
    if (hit && i == 9)
      check(forced && hit > forced,
            "forced solid site left forced layer");
    if (hit) prev = hit + strlen(rules[i]);
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design94-ok");
  return 0;
}
