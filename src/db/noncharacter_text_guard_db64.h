/* db noncharacter-text guard
   module (db-64): read-only audit
   of the canonical TEXT columns
   for a stored Unicode
   noncharacter: U+FDD0..U+FDEF
   plus the last two code points
   of every plane, U+FFFE/U+FFFF
   through U+10FFFE/U+10FFFF.
   Noncharacters are permanently
   reserved for internal use and
   are never assigned a character,
   so no writer following the
   standard stores one in text
   meant to be read back. Every
   earlier text facet passes one:
   it is stored as text (db-48),
   is not '' (db-49), is valid
   UTF-8 (db-50 even pins
   U+10FFFF as a clean boundary),
   holds no NUL (db-51), no
   C0/DEL byte (db-52), no C1
   control (db-61), no bidi
   control (db-62) and no Tags
   character (db-63), while
   unique, notnull, declaration,
   integrity, FK and orphan
   facets all pass. Yet a foreign
   writer can store a name or body
   carrying a code point no font
   can render and no reader can
   type back for a lookup: two
   stored names that look alike
   (or both blank where the
   noncharacter sits) are distinct
   rows, and a body can hide
   markers in code points every
   reader drops or shows as a
   replacement box. Doctor called
   it healthy. This module reads
   each present TEXT value by byte
   length and refuses the exact
   UTF-8 encodings EF B7 90..AF
   (U+FDD0..U+FDEF), EF BF BE/BF
   (U+FFFE/U+FFFF) and the
   four-byte plane endings
   F0..F4 with a second byte
   ending in hex F, then BF
   BE/BF. It only reports; it
   never creates, deletes, or
   repairs. Caller owns the
   handle. Scope is present text
   values only: NULL is an absence
   for the notnull/default
   verdicts, a blob is db-48's, an
   invalid UTF-8 sequence is
   db-50's (the refused encodings
   are themselves valid UTF-8, so
   the two verdicts never share a
   value), C0/DEL is db-52's, C1
   is db-61's, bidi is db-62's and
   Tags is db-63's. The neighbours
   stay clean on purpose:
   U+FDCF and U+FDF0 either side
   of the FDD0 block, U+FFFD
   REPLACEMENT CHARACTER and
   U+1FFFD/U+10FFFD just below a
   plane ending, private-use
   U+E000, variation-selector
   supplement U+E0100 that emoji
   presentation needs, and
   ordinary emoji are not this
   verdict. Members has no TEXT
   column, and messages.reply_to
   is not read at all (NULL there
   is the legacy opener spelling
   db-13 pins healthy). */
#ifndef TC_DB_NONCHARACTER_TEXT_GUARD_DB64_H
#define TC_DB_NONCHARACTER_TEXT_GUARD_DB64_H
#include <sqlite3.h>

/* Return codes for
   tc_db_noncharacter_text_guard_check. */
#define TC_DB_NONCHARACTER_TEXT_GUARD_OK 0
#define TC_DB_NONCHARACTER_TEXT_GUARD_EINVAL (-1)
#define TC_DB_NONCHARACTER_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   tag-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about a code point
   no reader can render. */
#define TC_DB_NONCHARACTER_TEXT_CLEAN 1
#define TC_DB_NONCHARACTER_TEXT_MISSING 0
#define TC_DB_NONCHARACTER_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds a
   noncharacter. WRONG is a view, a
   table missing a readable TEXT
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it clean),
   or a row holding a
   noncharacter in a TEXT column.
   MISSING is no object with that
   name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_noncharacter_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_noncharacter_text_guard_check(
        sqlite3 *db,
        tc_db_noncharacter_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   noncharacter, so every stored
   code point is one a reader can
   in principle render. */
long tc_db_noncharacter_text_guard_problems(
        const tc_db_noncharacter_text_guard *guard);

#endif
