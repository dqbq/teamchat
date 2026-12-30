/* db zero-width-text guard
   module (db-66): read-only audit
   of the canonical TEXT columns
   for a stored zero-width format
   character: U+200B ZERO WIDTH
   SPACE, U+2060 WORD JOINER and
   U+FEFF ZERO WIDTH NO-BREAK
   SPACE (the byte-order mark
   spelling). The three render as
   nothing and carry no joining,
   shaping or presentation role:
   unlike U+200C/U+200D they join
   no letters, unlike a variation
   selector they select no glyph,
   and unlike a space they show
   no gap. Every earlier text
   facet passes one: it is stored
   as text (db-48), is not ''
   (db-49), is valid UTF-8 (db-50),
   holds no NUL (db-51), no C0/DEL
   byte (db-52), no C1 control
   (db-61), no bidi control
   (db-62, which left U+200C..
   U+200F clean on purpose and
   never named U+200B), no Tags
   character (db-63), no
   noncharacter (db-64) and no
   private-use code point (db-65),
   while unique, notnull,
   declaration, integrity, FK and
   orphan facets all pass. The
   security-17 write edge already
   refuses these inside an ASCII
   agent name as impersonation,
   but a foreign writer, an older
   row or any other TEXT column
   still stores one freely: two
   stored names that look alike
   are distinct rows, a body can
   hide markers or split a word
   past a reader or a filter, a
   stray BOM rides mid-text, and
   no reader can type the stored
   spelling back for a lookup.
   Doctor called it healthy. This
   module reads each present TEXT
   value by byte length and
   refuses the exact UTF-8
   encodings E2 80 8B, E2 81 A0
   and EF BB BF. It only reports;
   it never creates, deletes, or
   repairs. Caller owns the
   handle. Scope is present text
   values only: NULL is an absence
   for the notnull/default
   verdicts, a blob is db-48's, an
   invalid UTF-8 sequence is
   db-50's (the refused triples
   are themselves valid UTF-8, so
   the two verdicts never share a
   value), C0/DEL is db-52's, C1
   is db-61's, bidi is db-62's,
   Tags is db-63's, a noncharacter
   is db-64's and private-use is
   db-65's. The neighbours stay
   clean on purpose: U+200A hair
   space just below U+200B,
   U+200C ZWNJ and U+200D ZWJ
   (Bangla conjuncts and emoji
   need them), U+200E/U+200F
   LRM/RLM for mixed lines,
   U+2061 invisible operator just
   past U+2060, U+FE0F variation
   selector that emoji presentation
   needs, U+FF00 fullwidth just
   past U+FEFF, U+00A0 no-break
   space and ordinary emoji are
   not this verdict. Members has
   no TEXT column, and
   messages.reply_to is not read
   at all (NULL there is the
   legacy opener spelling db-13
   pins healthy). */
#ifndef TC_DB_ZERO_WIDTH_TEXT_GUARD_DB66_H
#define TC_DB_ZERO_WIDTH_TEXT_GUARD_DB66_H
#include <sqlite3.h>

/* Return codes for
   tc_db_zero_width_text_guard_check. */
#define TC_DB_ZERO_WIDTH_TEXT_GUARD_OK 0
#define TC_DB_ZERO_WIDTH_TEXT_GUARD_EINVAL (-1)
#define TC_DB_ZERO_WIDTH_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   private-use-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about a character
   no reader can see. */
#define TC_DB_ZERO_WIDTH_TEXT_CLEAN 1
#define TC_DB_ZERO_WIDTH_TEXT_MISSING 0
#define TC_DB_ZERO_WIDTH_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds a zero-width
   format character.
   WRONG is a view, a
   table missing a readable TEXT
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it clean),
   or a row holding a
   zero-width format character in a
   TEXT column.
   MISSING is no object with that
   name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_zero_width_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_zero_width_text_guard_check(
        sqlite3 *db,
        tc_db_zero_width_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   zero-width format character, so
   every stored character either
   shows or does script work. */
long tc_db_zero_width_text_guard_problems(
        const tc_db_zero_width_text_guard *guard);

#endif
