/* reserved_confusable_security17: refuse agent names that
   impersonate a reserved identity by rendering like it
   while being a different database row (security-17).
   Pure logic, no sockets/SQLite/allocation, mirroring
   the header guards beside it.

   Why: the existing reserved-name guard compares ASCII
   case/space variants only, so "you" plus a zero-width
   space, fullwidth "ｙｏｕ", a Cyrillic/Greek homoglyph,
   "brain-GAS", "bra1ngas" or "you" plus a no-break space
   were all distinct agent rows that render as the owner
   or coordinator -- and, worse, the confusable "you"
   shapes are not classified reserved, so they bypassed
   the owner-token gate entirely even when a token is
   configured. Role names nobody may claim over HTTP
   (leader/admin/system/coordinator/moderator/root)
   were claimable outright. An invisible/format/bidi
   character inside an otherwise ASCII name is the same
   trick against any engineer ("security-17" + ZWSP),
   and malformed UTF-8 renders as replacement glyphs,
   so both are refused too.

   Scope is the public POST agent name only. Exact ASCII
   brainGAS/you/owner pass this guard unchanged: the
   existing guard still refuses brainGAS/owner and the
   owner token still gates "you" -- this module closes
   the lookalike bypass around them, it does not replace
   authentication, and owner impersonation by the exact
   name "you" remains possible until the owner token is
   configured in deployment. Ordinary names are
   untouched, including Bangla names (a zero-width joiner
   between non-ASCII letters is legitimate script, not
   impersonation) and internal-space names. */
#ifndef TC_SECURITY_RESERVED_CONFUSABLE_SECURITY17_H
#define TC_SECURITY_RESERVED_CONFUSABLE_SECURITY17_H

#include <stddef.h>

/* 1 if name must be refused at the public boundary:
   NULL/empty, malformed UTF-8, a control byte, a
   Unicode space, an invisible/format/bidi character in
   an ASCII-bearing name, or a name that folds to a
   reserved/role identity (brainGAS, you, owner, leader,
   admin, administrator, system, coordinator, moderator,
   root) once case, fullwidth/homoglyph/accented/math
   letterforms, leet digits, separators, combining marks
   and invisible characters are folded away -- unless it
   is the exact ASCII spelling of brainGAS/you/owner,
   which the existing guards own. */
int tc_security17_reserved_confusable_bad(const char *name);

#endif
