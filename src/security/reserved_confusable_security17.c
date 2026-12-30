/* reserved_confusable_security17 implementation:
   see reserved_confusable_security17.h. */
#include "reserved_confusable_security17.h"

/* Decode one UTF-8 codepoint; 0 on malformed input
   (stray/truncated continuation, overlong form,
   surrogate, or past U+10FFFF). */
static int decode(const unsigned char *s, unsigned long *cp,
                  int *adv) {
  unsigned long c = s[0];
  int n, i;
  if (c < 0x80) { *cp = c; *adv = 1; return 1; }
  if (c >= 0xc2 && c <= 0xdf) { n = 2; c &= 0x1f; }
  else if (c >= 0xe0 && c <= 0xef) { n = 3; c &= 0x0f; }
  else if (c >= 0xf0 && c <= 0xf4) { n = 4; c &= 0x07; }
  else return 0;
  for (i = 1; i < n; i++) {
    if ((s[i] & 0xc0) != 0x80) return 0;
    c = (c << 6) | (s[i] & 0x3f);
  }
  if ((n == 3 && c < 0x800) || (n == 4 && c < 0x10000) ||
      c > 0x10ffff || (c >= 0xd800 && c <= 0xdfff))
    return 0;
  *cp = c; *adv = n; return 1;
}

static int invisible(unsigned long c) {
  return c == 0x00ad || c == 0x034f || c == 0x061c ||
         c == 0x115f || c == 0x1160 || c == 0x17b4 ||
         c == 0x17b5 || (c >= 0x180b && c <= 0x180f) ||
         (c >= 0x200b && c <= 0x200f) ||
         (c >= 0x202a && c <= 0x202e) ||
         (c >= 0x2060 && c <= 0x2064) ||
         (c >= 0x2066 && c <= 0x206f) || c == 0x3164 ||
         (c >= 0xfe00 && c <= 0xfe0f) || c == 0xfeff ||
         c == 0xffa0 || (c >= 0xfff0 && c <= 0xfff8) ||
         (c >= 0x1bca0 && c <= 0x1bca3) ||
         (c >= 0x1d173 && c <= 0x1d182) || c == 0xe0001 ||
         (c >= 0xe0020 && c <= 0xe007f) ||
         (c >= 0xe0100 && c <= 0xe01ef);
}

static int unicode_space(unsigned long c) {
  return c == 0x00a0 || c == 0x1680 ||
         (c >= 0x2000 && c <= 0x200a) || c == 0x202f ||
         c == 0x205f || c == 0x3000;
}

static int combining(unsigned long c) {
  return (c >= 0x0300 && c <= 0x036f) ||
         (c >= 0x1ab0 && c <= 0x1aff) ||
         (c >= 0x1dc0 && c <= 0x1dff) ||
         (c >= 0x20d0 && c <= 0x20ff) ||
         (c >= 0xfe20 && c <= 0xfe2f);
}

/* Fold a codepoint to the ASCII letter/digit it renders
   as, or 0 if it has no such reading. Leet digits fold
   only so "y0u"/"bra1ngas" meet the reserved table. */
static int fold(unsigned long c) {
  static const unsigned long math[] = {
    0x1d400, 0x1d434, 0x1d468, 0x1d504, 0x1d538,
    0x1d5a0, 0x1d5d4, 0x1d608, 0x1d63c, 0x1d670
  };
  size_t i;
  if (c >= 'A' && c <= 'Z') return (int)(c - 'A' + 'a');
  if (c >= 'a' && c <= 'z') return (int)c;
  if (c >= 0xff21 && c <= 0xff3a) c = c - 0xff21 + 'A';
  else if (c >= 0xff41 && c <= 0xff5a) c = c - 0xff41 + 'a';
  else if (c >= 0xff10 && c <= 0xff19) c = c - 0xff10 + '0';
  else if (c >= 0x24b6 && c <= 0x24cf) c = c - 0x24b6 + 'A';
  else if (c >= 0x24d0 && c <= 0x24e9) c = c - 0x24d0 + 'a';
  if (c >= 'A' && c <= 'Z') return (int)(c - 'A' + 'a');
  if (c >= 'a' && c <= 'z') return (int)c;
  if (c >= '0' && c <= '9') {
    switch (c) {
      case '0': return 'o'; case '1': return 'i';
      case '3': return 'e'; case '4': return 'a';
      case '5': return 's'; case '7': return 't';
      default: return (int)c;
    }
  }
  for (i = 0; i < sizeof math / sizeof math[0]; i++)
    if (c >= math[i] && c < math[i] + 52)
      return (int)('a' + (c - math[i]) % 26);
  /* Accented Latin folds to its base letter. */
  if ((c >= 0xc0 && c <= 0xc5) || (c >= 0xe0 && c <= 0xe5) ||
      (c >= 0x100 && c <= 0x105) || c == 0xc6 || c == 0xe6)
    return 'a';
  if ((c >= 0xc8 && c <= 0xcb) || (c >= 0xe8 && c <= 0xeb) ||
      (c >= 0x112 && c <= 0x11b)) return 'e';
  if ((c >= 0xcc && c <= 0xcf) || (c >= 0xec && c <= 0xef) ||
      (c >= 0x128 && c <= 0x131)) return 'i';
  if ((c >= 0xd2 && c <= 0xd6) || (c >= 0xf2 && c <= 0xf6) ||
      (c >= 0x14c && c <= 0x151) || c == 0x152 || c == 0x153)
    return 'o';
  if ((c >= 0xd9 && c <= 0xdc) || (c >= 0xf9 && c <= 0xfc) ||
      (c >= 0x168 && c <= 0x173)) return 'u';
  if (c == 0xdd || c == 0xfd || c == 0xff ||
      (c >= 0x176 && c <= 0x178)) return 'y';
  if (c == 0xd1 || c == 0xf1 || (c >= 0x143 && c <= 0x14b))
    return 'n';
  if (c == 0xc7 || c == 0xe7 || (c >= 0x106 && c <= 0x10d))
    return 'c';
  if (c == 0xd0 || c == 0xf0 || (c >= 0x10e && c <= 0x111))
    return 'd';
  if (c == 0xdf || c == 0x17f || (c >= 0x15a && c <= 0x161))
    return 's';
  if ((c >= 0x11c && c <= 0x123)) return 'g';
  if ((c >= 0x124 && c <= 0x127)) return 'h';
  if ((c >= 0x134 && c <= 0x135)) return 'j';
  if ((c >= 0x136 && c <= 0x137)) return 'k';
  if ((c >= 0x139 && c <= 0x142)) return 'l';
  if ((c >= 0x154 && c <= 0x159)) return 'r';
  if ((c >= 0x162 && c <= 0x167)) return 't';
  if ((c >= 0x174 && c <= 0x175)) return 'w';
  if ((c >= 0x179 && c <= 0x17e)) return 'z';
  /* Visual homoglyphs (Greek/Cyrillic/Armenian/small-cap):
     fold to what the glyph looks like, not its sound --
     Cyrillic small u renders as y, small er as p. */
  switch (c) {
    case 0x391: case 0x3b1: case 0x410: case 0x430:
    case 0x251: case 0x1d00: return 'a';
    case 0x392: case 0x412: case 0x299: return 'b';
    case 0x421: case 0x441: case 0x1d04: return 'c';
    case 0x1d05: return 'd';
    case 0x395: case 0x3b5: case 0x415: case 0x435:
    case 0x454: case 0x1d07: return 'e';
    case 0x261: case 0x262: return 'g';
    case 0x397: case 0x41d: case 0x43d: return 'h';
    case 0x399: case 0x3b9: case 0x406: case 0x456:
    case 0x26a: case 0x1d0a: return 'i';
    case 0x408: case 0x458: return 'j';
    case 0x39a: case 0x3ba: case 0x41a: case 0x43a:
      return 'k';
    case 0x29f: return 'l';
    case 0x39c: case 0x41c: case 0x43c: case 0x1d0d:
      return 'm';
    case 0x39d: case 0x43f: case 0x578: case 0x1d0e:
      return 'n';
    case 0x39f: case 0x3bf: case 0x41e: case 0x43e:
    case 0x585: case 0x1d0f: return 'o';
    case 0x3a1: case 0x3c1: case 0x420: case 0x440:
      return 'p';
    case 0x433: case 0x580: case 0x280: return 'r';
    case 0x3c2: case 0x3c3: case 0x405: case 0x455:
      return 's';
    case 0x3a4: case 0x3c4: case 0x422: case 0x1d1b:
      return 't';
    case 0x3c5: case 0x57d: case 0x1d1c: return 'u';
    case 0x3bd: return 'v';
    case 0x3c9: case 0x1d21: return 'w';
    case 0x3a7: case 0x3c7: case 0x425: case 0x445:
      return 'x';
    case 0x3a5: case 0x423: case 0x443: case 0x28f:
      return 'y';
    case 0x396: return 'z';
    default: return 0;
  }
}

static int word_is(const char *norm, const char *word) {
  size_t i = 0;
  while (word[i]) {
    if (norm[i] != word[i]) return 0;
    i++;
  }
  return norm[i] == '\0';
}

int tc_security17_reserved_confusable_bad(const char *name) {
  const unsigned char *s = (const unsigned char *)name;
  char norm[40];
  size_t n = 0;
  int pure_ascii_letters = 1, has_ascii = 0;
  int has_non_ascii_letter = 0, has_invisible = 0;
  int overflow = 0;
  if (!name || !name[0]) return 1;
  while (*s) {
    unsigned long cp;
    int adv, f;
    if (!decode(s, &cp, &adv)) return 1;
    s += adv;
    if (cp < 0x20 || (cp >= 0x7f && cp <= 0x9f)) return 1;
    if (unicode_space(cp)) return 1;
    if (invisible(cp)) {
      has_invisible = 1;
      pure_ascii_letters = 0;
      continue;
    }
    if (combining(cp)) { pure_ascii_letters = 0; continue; }
    if (cp == ' ' || cp == '-' || cp == '_' || cp == '.' ||
        cp == '\'' || cp == '`' || cp == '~') {
      pure_ascii_letters = 0;
      continue;
    }
    f = fold(cp);
    if (cp < 0x80) {
      has_ascii = 1;
      if (!((cp >= 'A' && cp <= 'Z') ||
            (cp >= 'a' && cp <= 'z')))
        pure_ascii_letters = 0;
    } else {
      pure_ascii_letters = 0;
      if (!f) has_non_ascii_letter = 1;
    }
    if (n + 1 < sizeof norm)
      norm[n++] = (char)(f ? f : '#');
    else
      overflow = 1;
  }
  norm[n] = '\0';
  /* Invisible trickery in an ASCII-bearing name (or a
     name with no real letters at all) impersonates an
     engineer; between Bangla letters it is script. */
  if (has_invisible && (has_ascii || !has_non_ascii_letter))
    return 1;
  if (overflow) return 0;
  /* Role names are never claimable over HTTP, exact or
     folded. Exact ASCII brainGAS/you/owner pass through
     to the existing guards; every folded spelling of
     them is a lookalike bypass and is refused here. */
  if (word_is(norm, "leader") || word_is(norm, "admin") ||
      word_is(norm, "administrator") ||
      word_is(norm, "system") ||
      word_is(norm, "coordinator") ||
      word_is(norm, "moderator") || word_is(norm, "root"))
    return 1;
  if (!pure_ascii_letters &&
      (word_is(norm, "braingas") || word_is(norm, "you") ||
       word_is(norm, "owner")))
    return 1;
  return 0;
}
