/* Unit guard for reserved_confusable_security17
   (security-17): lookalike reserved/role names, invisible
   characters in ASCII names and malformed UTF-8 are bad;
   exact ASCII brainGAS/you/owner pass through to the
   existing guards and ordinary names are untouched. */
#include <stdio.h>
#include "../src/security/reserved_confusable_security17.h"

static int fails;
static void check(const char *label, const char *name, int want) {
  int got = tc_security17_reserved_confusable_bad(name);
  if (got != want) {
    printf("FAIL %s: got %d want %d\n", label, got, want);
    fails++;
  }
}

int main(void) {
  /* Confusable owner/coordinator spellings: every one is
     a distinct row rendering as the reserved identity,
     and the "you" shapes bypassed the owner-token gate
     because they were not classified reserved. */
  check("you+ZWSP", "you\xe2\x80\x8b", 1);
  check("BOM+you", "\xef\xbb\xbf" "you", 1);
  check("fullwidth you", "\xef\xbd\x99\xef\xbd\x8f\xef\xbd\x95", 1);
  check("cyrillic a in brainGAS", "br\xd0\xb0" "inGAS", 1);
  check("cyrillic u renders y", "\xd1\x83" "ou", 1);
  check("greek o in you", "y\xce\xbf" "u", 1);
  check("brain-GAS", "brain-GAS", 1);
  check("brain GAS", "brain GAS", 1);
  check("bra1ngas", "bra1ngas", 1);
  check("y0u", "y0u", 1);
  check("own3r", "own3r", 1);
  check("you+NBSP", "you\xc2\xa0", 1);
  check("you+bidi override", "you\xe2\x80\xae", 1);
  check("you+combining acute", "you\xcc\x81", 1);
  check("accented you", "y\xc3\xb3" "u", 1);
  check("math bold you",
        "\xf0\x9d\x90\xb2\xf0\x9d\x90\xa8\xf0\x9d\x90\xae", 1);
  check("padded you", " you ", 1);

  /* Role names are unclaimable exact or folded, and an
     invisible character impersonates any engineer. */
  check("leader", "leader", 1);
  check("Leader", "Leader", 1);
  check("admin", "admin", 1);
  check("system", "system", 1);
  check("coordinator", "coordinator", 1);
  check("moderator", "moderator", 1);
  check("root", "root", 1);
  check("engineer+ZWSP", "security-17\xe2\x80\x8b", 1);
  check("ZWSP only", "\xe2\x80\x8b", 1);

  /* Malformed UTF-8 and controls render as replacement
     glyphs or nothing: no identity may hide there. */
  check("null", NULL, 1);
  check("empty", "", 1);
  check("invalid byte", "\xff" "you", 1);
  check("overlong slash", "\xc0\xaf", 1);
  check("surrogate", "\xed\xa0\x80", 1);
  check("truncated", "you\xe2\x80", 1);
  check("control", "you\x01", 1);
  check("del", "you\x7f", 1);

  /* Exact ASCII reserved names pass through: the older
     guard refuses brainGAS/owner, the token gates you. */
  check("you exact", "you", 0);
  check("YOU exact", "YOU", 0);
  check("brainGAS exact", "brainGAS", 0);
  check("owner exact", "owner", 0);

  /* Ordinary names untouched, Bangla script included:
     a ZWJ between Bangla letters is legitimate. */
  check("engineer", "security-17", 0);
  check("internal space", "John Smith", 0);
  check("prover", "prover", 0);
  check("brainGAS2", "brainGAS2", 0);
  check("you2", "you2", 0);
  check("leader-01", "leader-01", 0);
  check("admin-17", "admin-17", 0);
  check("you bang", "you!", 0);
  check("accented ordinary", "Jos\xc3\xa9", 0);
  check("decomposed ordinary", "Jose\xcc\x81", 0);
  check("bangla ZWJ conjunct",
        "\xe0\xa6\x95\xe0\xa7\x8d\xe2\x80\x8d\xe0\xa6\xb7", 0);
  check("long ordinary",
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa", 0);

  if (fails) {
    printf("security17-reserved-confusable: %d failures\n", fails);
    return 1;
  }
  printf("security17-reserved-confusable-ok\n");
  return 0;
}
