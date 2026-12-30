/* PAGE proof scroll-inset morphology
   guard (design-86, owner #1566 HELD):
   PROOF ONLY, no PAGE/staged edit, no
   live look change, no deploy.
   Distinct from 82 (foreground ink),
   81 (typeface), 80 (figures), 79
   (case), 76 (font-size), 75
   (font-weight), 73 (letter-spacing),
   70 (line-height), 68 (padding inset,
   which explicitly left this spend
   outside its family as a scroll
   inset), 67 (background paint), 66
   (grid tracks), 65 (sizing), 60
   (spacing-step census, which only
   counts its space-4 step), 30
   (reflow, which only asserts no
   overflow clipping) and 37/40/42
   (property lists): none bind the
   scroll family as one morphology.
   It is 1 of 104 proof declarations:
   the log alone carries a scroll
   inset, scroll-padding-block at
   var(--tc-space-4) in the base
   layer, so a message scrolled to
   either block edge of the log stops
   one space-4 step clear of that
   edge instead of touching it. One
   value on the logical block axis
   insets both ends alike; the inline
   axis spends nothing. No scroll
   margin on the messages themselves,
   no smooth scroll behaviour, snap,
   overscroll or scrollbar styling
   and no overflow declaration can
   open a second scroll route, and
   narrow, contrast, motion and
   forced layers re-scroll nothing.
   Composer untouched. CI judge; no
   local build. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *css;
static int fails;
static void check(int ok, const char *what) {
  if (!ok) { fprintf(stderr, "design86: %s\n", what); fails++; }
}
static int count_of(const char *needle) {
  int n = 0; const char *p = css; size_t len = strlen(needle);
  while ((p = strstr(p, needle)) != NULL) { n++; p += len; }
  return n;
}
/* The sole scroll rule, exactly as staged:
   gap and padding neighbours pin it to
   the log, never a message or card. */
static const char log_rule[] =
  "  #log {\n"
  "    gap: var(--tc-space-3);\n"
  "    padding: var(--tc-space-1);\n"
  "    scroll-padding-block: var(--tc-space-4);\n"
  "  }";
int main(void) {
  FILE *f = fopen("src/design/proof-main.css", "rb");
  long size; const char *narrow, *contrast;
  const char *motion, *forced, *hit;
  if (!f) { fprintf(stderr, "design86: no proof css\n");
    return 1; }
  fseek(f, 0, SEEK_END); size = ftell(f);
  fseek(f, 0, SEEK_SET);
  css = malloc((size_t)size + 1);
  if (!css || fread(css, 1, (size_t)size, f) != (size_t)size) {
    fprintf(stderr, "design86: unreadable proof css\n");
    fclose(f); return 1;
  }
  fclose(f); css[size] = '\0';
  /* Census: one scroll spend in the whole
     proof, at rule indent, one bare token. */
  check(count_of("scroll-") == 1 &&
        count_of("\n    scroll-padding-block:") == 1,
        "scroll census drifted");
  check(count_of("scroll-padding-block: "
                 "var(--tc-space-4);") == 1,
        "scroll inset value drifted");
  /* No second scroll route opens: no margin
     on scrolled-to children, no behaviour,
     snap, overscroll or scrollbar styling,
     no inline-axis or physical longhand and
     no overflow declaration beside it. */
  check(!strstr(css, "scroll-margin") &&
        !strstr(css, "scroll-behavior") &&
        !strstr(css, "scroll-snap") &&
        !strstr(css, "scroll-padding-inline") &&
        !strstr(css, "scroll-padding-top") &&
        !strstr(css, "scroll-padding-bottom") &&
        !strstr(css, "scroll-padding-left") &&
        !strstr(css, "scroll-padding-right") &&
        !strstr(css, "overscroll") &&
        !strstr(css, "scrollbar") &&
        !strstr(css, "overflow") &&
        !strstr(css, "-webkit-overflow-scrolling"),
        "scroll escaped its sole block inset");
  /* The inset stays a spacing token: no raw
     length, percentage or computed value. */
  hit = strstr(css, "scroll-padding-block:");
  check(hit != NULL, "scroll inset missing");
  if (hit) {
    const char *end = strchr(hit, ';');
    check(end && (size_t)(end - hit) ==
          strlen("scroll-padding-block: "
                 "var(--tc-space-4)"),
          "scroll inset must stay one bare token");
  }
  narrow = strstr(css, "@media screen and (max-width: 900px)");
  contrast = strstr(css, "@media (prefers-contrast: more)");
  motion = strstr(css, "@media (prefers-reduced-motion: reduce)");
  forced = strstr(css, "@media (forced-colors: active)");
  check(narrow && contrast && motion && forced &&
        narrow < contrast && contrast < motion &&
        motion < forced,
        "proof media layer order drifted");
  /* Selector and layer binding: the log rule
     sits in base, so narrow, contrast,
     motion and forced re-scroll nothing. */
  hit = strstr(css, log_rule);
  check(hit && hit < narrow,
        "base scroll selector binding drifted");
  check(strstr(css, "gradient(") == NULL,
        "no decorative gradients");
  check(strstr(css, ".tc-composer") == NULL,
        "proof piece must not touch composer");
  free(css);
  if (fails) return 1;
  puts("page-proof-main-design86-ok");
  return 0;
}
