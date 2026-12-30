/* db replacement-text guard
   module (db-69): read-only
   audit of the canonical TEXT
   columns for a stored U+FFFD
   REPLACEMENT CHARACTER. That
   code point is the scar a
   lossy decoder leaves where
   the original bytes could not
   be read: once it is stored,
   the name, topic, task or
   body no longer holds what
   its writer sent, two
   different originals can
   collapse to one stored
   spelling, and no reader can
   recover or type back the
   lost text. A foreign writer
   or a bad import can store
   one today and doctor calls
   it healthy. Every earlier
   text facet passes one: it
   is stored as text (db-48),
   is not '' (db-49), is valid
   UTF-8 (db-50), holds no NUL
   (db-51), no C0/DEL byte
   (db-52), no C1 control
   (db-61), no bidi control
   (db-62), no Tags character
   (db-63), no noncharacter
   (db-64, which left U+FFFD
   clean as a neighbour of
   U+FFFE), no private-use
   code point (db-65, same
   neighbour), no zero-width
   format character (db-66)
   and no line or paragraph
   separator (db-67), while
   unique, notnull,
   declaration, integrity, FK
   and orphan facets all pass.
   This module reads each
   present TEXT value by byte
   length and refuses the
   exact UTF-8 encoding
   EF BF BD. It only reports;
   it never creates, deletes,
   or repairs. Caller owns the
   handle. Scope is present
   text values only: NULL is
   an absence for the
   notnull/default verdicts, a
   blob is db-48's, an invalid
   or truncated UTF-8 sequence
   such as a trailing EF BF
   is db-50's (the refused
   triple is itself valid
   UTF-8, so the two verdicts
   never share a value), C0/DEL
   is db-52's, C1 is db-61's,
   bidi is db-62's, Tags is
   db-63's, a noncharacter is
   db-64's, private-use is
   db-65's, zero-width is
   db-66's and a separator is
   db-67's. The neighbours
   stay clean on purpose:
   U+FFFC object replacement
   character just below
   U+FFFD, U+00A0 no-break
   space, tab/LF/CR whitespace
   db-52 allows, Bangla text
   and ordinary emoji are not
   this verdict. Members has
   no TEXT column, and
   messages.reply_to is not
   read at all (NULL there is
   the legacy opener spelling
   db-13 pins healthy). */
#ifndef TC_DB_REPLACEMENT_TEXT_GUARD_DB69_H
#define TC_DB_REPLACEMENT_TEXT_GUARD_DB69_H
#include <sqlite3.h>

/* Return codes for
   tc_db_replacement_text_guard_check. */
#define TC_DB_REPLACEMENT_TEXT_GUARD_OK 0
#define TC_DB_REPLACEMENT_TEXT_GUARD_EINVAL (-1)
#define TC_DB_REPLACEMENT_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   separator-text guard there is
   no PRESENT: the expected state
   is an absence, spelled CLEAN
   so an operator never reads
   "present" as good news about
   text already lost. */
#define TC_DB_REPLACEMENT_TEXT_CLEAN 1
#define TC_DB_REPLACEMENT_TEXT_MISSING 0
#define TC_DB_REPLACEMENT_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds a replacement
   character. WRONG is a view, a
   table missing a readable TEXT
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it clean),
   or a row holding U+FFFD in a
   TEXT column. MISSING is no
   object with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_replacement_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_replacement_text_guard_check(
        sqlite3 *db,
        tc_db_replacement_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   replacement character, so no
   stored value is the scar of a
   lossy decode. */
long tc_db_replacement_text_guard_problems(
        const tc_db_replacement_text_guard *guard);

#endif
