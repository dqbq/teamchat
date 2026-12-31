/* PAGE proof 3px/three-pixel
   morphology guard (design-96,
   owner #1566 HELD): PROOF ONLY,
   no PAGE or staged edit, no live
   look change, no deploy.
   Distinct from 95 (2px focus-ring
   width and offset pairs), 94
   (solid line style, which counts
   this rail among ten solid lines
   but never isolates its width),
   92 (1px frames plus calc type
   bumps), 91 (none switch-off),
   89 (forced system paint) and
   61 (border triples, which bind
   frame and rail shapes without
   naming 3px as a morphology):
   none bind 3px itself. It is 1
   of 104 proof declarations, the
   sole three-pixel spend and the
   last base rule: the order card
   inline-start rail, 3px solid
   order-accent token, laid over
   the grouped 1px frame the card
   shares with .item just above,
   so an order reads by a rail
   three times the hairline, never
   colour alone. The two message
   rails above it spend the
   space-1 token instead, so 3px
   is the card rail width only --
   never an outline, spacing,
   radius or type route -- and
   narrow, contrast, motion and
   forced spend no 3px at all:
   forced recolours the card frame
   CanvasText and leaves the rail
   width standing. Composer
   untouched. CI judge; no local
   build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design96: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* The sole 3px site, exactly as staged:
   last base rule, closing the base
   layer before the narrow media. */
static const char *const rule =
  "  .tc-order-card {\n"
  "    border-inline-start: 3px solid var(--tc-order-accent);\n"
  "  }\n"
  "}\n"
  "\n"
  "@media screen and (max-width: 900px)";
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *narrow, *forced;
  const char *hit, *grouped;
  if (!f) { fprintf(stderr, "design96: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design96: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: one 3px declaration in the
     whole proof, comment included, on
     the order-card rail; the other two
     inline-start rails spend the
     space-1 token, and no negative or
     second 3px hides anywhere. */
  check(count_of("3px") == 1 &&
        count_of("-3px") == 0 &&
        count_of("border-inline-start:") == 3 &&
        count_of("border-inline-start: var(--tc-space-1) solid") == 2 &&
        count_of("border-inline-start: 3px solid var(--tc-order-accent);") == 1,
        "3px census drifted");
  /* No longhand route redraws a rail
     or ring at three pixels, and no
     other property spends it. */
  check(!strstr(css, "border-width") &&
        !strstr(css, "outline-width") &&
        !strstr(css, "outline: 3px") &&
        !strstr(css, "outline-offset: 3px"),
        "3px escaped as sole card rail width");
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  forced = strstr(css, "@media (forced-colors: active)");
  check(narrow && forced && narrow < forced,
        "layer markers drifted");
  /* Layer binding: the sole 3px lands
     in base, before narrow, so narrow,
     contrast, motion and forced spend
     none; forced only recolours the
     card frame, width left standing. */
  hit = strstr(css, "3px");
  if (narrow && forced) {
    check(hit && hit < narrow,
          "3px spent outside base layer");
    check(strstr(forced,
          "header, .card, .m, .item, .tc-order-card {\n"
          "    border-color: CanvasText;") != NULL,
          "forced card recolour drifted");
  }
  /* Selector-context binding: the
     grouped 1px frame the card shares
     with .item comes first, then the
     exact 3px rail block closes base. */
  grouped = strstr(css, "  .item, .tc-order-card {");
  check(grouped && hit && grouped < hit,
        "grouped frame must precede 3px rail");
  check(strstr(css, rule) != NULL,
        "3px rule drifted");
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design96-ok");
  return 0;
}
