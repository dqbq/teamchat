/* db separator-text guard
   module (db-67): read-only audit
   of the canonical TEXT columns
   for a stored line or paragraph
   separator: U+2028 LINE
   SEPARATOR (the only Zl code
   point) and U+2029 PARAGRAPH
   SEPARATOR (the only Zp). The
   write edge canonicalises every
   C0 byte to a space before
   storage, so no value it stores
   carries a line break at all,
   and every reader here is line
   oriented: one message, task or
   room per line. A separator
   reintroduces the break the
   edge removed, invisibly in
   most fonts: a body can forge
   a second line that looks like
   another message, a name or
   topic splits across lines in
   the log and the terminal, and
   no reader can type the stored
   spelling back for a lookup.
   Every earlier text facet
   passes one: it is stored as
   text (db-48), is not ''
   (db-49), is valid UTF-8
   (db-50), holds no NUL (db-51),
   no C0/DEL byte (db-52), no C1
   control (db-61), no bidi
   control (db-62, which left
   U+2028/U+2029 clean on purpose
   as neighbours of U+202A), no
   Tags character (db-63), no
   noncharacter (db-64), no
   private-use code point (db-65)
   and no zero-width format
   character (db-66), while
   unique, notnull, declaration,
   integrity, FK and orphan
   facets all pass. Doctor
   called it healthy. This
   module reads each present TEXT
   value by byte length and
   refuses the exact UTF-8
   encodings E2 80 A8 and
   E2 80 A9. It only reports; it
   never creates, deletes, or
   repairs. Caller owns the
   handle. Scope is present text
   values only: NULL is an absence
   for the notnull/default
   verdicts, a blob is db-48's,
   an invalid UTF-8 sequence is
   db-50's (the refused triples
   are themselves valid UTF-8, so
   the two verdicts never share a
   value), C0/DEL is db-52's, C1
   is db-61's, bidi is db-62's,
   Tags is db-63's, a
   noncharacter is db-64's,
   private-use is db-65's and
   zero-width is db-66's. The
   neighbours stay clean on
   purpose: U+2027 hyphenation
   point just below U+2028,
   U+202F narrow no-break space
   past the bidi block, U+00A0
   no-break space, tab/LF/CR
   whitespace db-52 allows, and
   ordinary emoji are not this
   verdict. Members has no TEXT
   column, and messages.reply_to
   is not read at all (NULL there
   is the legacy opener spelling
   db-13 pins healthy). */
#ifndef TC_DB_SEPARATOR_TEXT_GUARD_DB67_H
#define TC_DB_SEPARATOR_TEXT_GUARD_DB67_H
#include <sqlite3.h>

/* Return codes for
   tc_db_separator_text_guard_check. */
#define TC_DB_SEPARATOR_TEXT_GUARD_OK 0
#define TC_DB_SEPARATOR_TEXT_GUARD_EINVAL (-1)
#define TC_DB_SEPARATOR_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   zero-width-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about a break no
   reader can see coming. */
#define TC_DB_SEPARATOR_TEXT_CLEAN 1
#define TC_DB_SEPARATOR_TEXT_MISSING 0
#define TC_DB_SEPARATOR_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds a line or
   paragraph separator.
   WRONG is a view, a
   table missing a readable TEXT
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it clean),
   or a row holding a
   separator in a TEXT column.
   MISSING is no object with that
   name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_separator_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_separator_text_guard_check(
        sqlite3 *db,
        tc_db_separator_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   line or paragraph separator, so
   every stored value stays on the
   one line its reader prints. */
long tc_db_separator_text_guard_problems(
        const tc_db_separator_text_guard *guard);

#endif
