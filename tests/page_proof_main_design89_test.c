/* PAGE proof forced-colours system-paint
   morphology guard (design-89, owner
   #1566 HELD): PROOF ONLY, no PAGE or
   staged edit, no live look change, no
   deploy. Distinct from 86 (scroll
   inset), 82 (foreground ink, which
   only notes forced system colours
   stay off text), 61 (border triples),
   63 (outline family), 36 (conditional
   layers) and 32 (colour roles, which
   only counts CanvasText twice and
   Highlight three times): none bind
   the system-paint family as one
   ordered morphology. It is 5 of 104
   proof declarations, every one in
   the forced-colors layer, in source
   order: CanvasText repaints the
   grouped frame border-color, then
   Highlight draws the active room
   outline, Highlight repaints the
   owner rail, CanvasText repaints the
   order rail, and Highlight repaints
   the focus outline colour. So frames
   and the order rail take the plain
   system ink while the three sovereign
   marks -- active room, owner, focus
   -- take the system highlight, and
   no token, raw colour, currentColor
   or other system colour can repaint
   a forced edge. Base, narrow,
   contrast and motion spend no system
   paint. Composer untouched. CI
   judge; no local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design89: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* The five system-paint rules, exactly as
   staged, in source order. */
static const char *const rules[5] = {
  "  header, .card, .m, .item, .tc-order-card {\n"
  "    border-color: CanvasText;\n"
  "    box-shadow: none;\n"
  "  }",
  "  .room.on {\n"
  "    outline: 2px solid Highlight;\n"
  "    outline-offset: -2px;\n"
  "    box-shadow: none;\n"
  "  }",
  "  .tc-msg--owner { border-inline-start-color: "
  "Highlight; }",
  "  .tc-msg--order { border-inline-start-color: "
  "CanvasText; }",
  "  .m:focus-within { outline-color: Highlight; }",
};
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *forced, *prev, *hit;
  int i;
  if (!f) { fprintf(stderr, "design89: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design89: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: five system paints, two plain
     system ink and three system highlight,
     each ending its declaration. The header
     comment names Highlight in prose, so
     only declaration endings are counted. */
  check(count_of(" CanvasText;") == 2 &&
        count_of(" Highlight;") == 3,
        "system-paint census drifted");
  /* No other system colour and no inherited
     ink can open a second forced route. */
  check(!strstr(css, "currentColor") &&
        !strstr(css, "Canvas;") &&
        !strstr(css, "ButtonFace") &&
        !strstr(css, "ButtonText") &&
        !strstr(css, "ButtonBorder") &&
        !strstr(css, "Field") &&
        !strstr(css, "GrayText") &&
        !strstr(css, "LinkText") &&
        !strstr(css, "ActiveText") &&
        !strstr(css, "VisitedText") &&
        !strstr(css, "Mark") &&
        !strstr(css, "SelectedItem") &&
        !strstr(css, "AccentColor"),
        "system paint escaped its two colours");
  forced = strstr(css, "@media (forced-colors: active)");
  check(forced != NULL, "forced layer missing");
  /* Layer binding: every system paint sits
     after the forced marker, so base,
     narrow, contrast and motion spend none,
     and forced stays the final layer. */
  if (forced) {
    check(strstr(forced + 1, "@media") == NULL,
          "forced layer must stay last");
    hit = strstr(css, " CanvasText;");
    check(hit && hit > forced,
          "CanvasText spent outside forced");
    hit = strstr(css, " Highlight;");
    check(hit && hit > forced,
          "Highlight spent outside forced");
  }
  /* Selector, property and value binding in
     source order: grouped frames, active
     room, owner rail, order rail, focus. */
  prev = forced;
  for (i = 0; i < 5; i++) {
    hit = prev ? strstr(prev, rules[i]) : NULL;
    check(hit != NULL, "system-paint rule drifted");
    if (hit) prev = hit + strlen(rules[i]);
  }
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design89-ok");
  return 0;
}
