/* db tag-text guard module
   (db-63): read-only audit of the
   canonical TEXT columns for a
   stored Unicode Tags character,
   U+E0000 to U+E007F: the
   deprecated language-tag plane
   (U+E0001 LANGUAGE TAG, tag
   letters U+E0020..U+E007E,
   U+E007F CANCEL TAG, and the
   unassigned rest of the block).
   Every earlier text facet passes
   one: it is stored as text
   (db-48), is not '' (db-49), is
   valid UTF-8 (db-50), holds no
   NUL (db-51), no C0/DEL byte
   (db-52), no C1 control (db-61)
   and no bidi control (db-62),
   while unique, notnull,
   declaration, integrity, FK and
   orphan facets all pass. Yet a
   foreign writer can store a name
   or body carrying tag letters
   that render as nothing: a
   second, invisible message
   inside the visible one -- the
   classic smuggled-instruction
   channel -- and no reader of
   the room, log or terminal can
   see it, type it back for a
   lookup, or tell two stored
   names apart. Doctor called it
   healthy. This module reads
   each present TEXT value by byte
   length and refuses the exact
   four-byte UTF-8 encodings
   F3 A0 80 80..BF and
   F3 A0 81 80..BF. It only
   reports; it never creates,
   deletes, or repairs. Caller
   owns the handle. Scope is
   present text values only: NULL
   is an absence for the
   notnull/default verdicts, a
   blob is db-48's, an invalid
   UTF-8 sequence is db-50's (the
   refused quads are themselves
   valid UTF-8, so the two
   verdicts never share a value),
   C0/DEL is db-52's, C1 is
   db-61's and bidi is db-62's.
   The neighbours stay clean on
   purpose: private-use U+E000
   (EE 80 80), variation-selector
   supplement U+E0100..U+E01EF
   (F3 A0 84..87 ..) that emoji
   presentation needs, unassigned
   U+E0080 under F3 A0 82, and
   ordinary emoji are not this
   verdict. Members has no TEXT
   column, and messages.reply_to
   is not read at all (NULL there
   is the legacy opener spelling
   db-13 pins healthy). */
#ifndef TC_DB_TAG_TEXT_GUARD_DB63_H
#define TC_DB_TAG_TEXT_GUARD_DB63_H
#include <sqlite3.h>

/* Return codes for
   tc_db_tag_text_guard_check. */
#define TC_DB_TAG_TEXT_GUARD_OK 0
#define TC_DB_TAG_TEXT_GUARD_EINVAL (-1)
#define TC_DB_TAG_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   bidi-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about an invisible
   tag no reader can see. */
#define TC_DB_TAG_TEXT_CLEAN 1
#define TC_DB_TAG_TEXT_MISSING 0
#define TC_DB_TAG_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds a Tags-block
   character. WRONG is a view, a
   table missing a readable TEXT
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it clean),
   or a row holding a Tags
   character
   in a TEXT column. MISSING is no
   object with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_tag_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_tag_text_guard_check(
        sqlite3 *db,
        tc_db_tag_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   Tags character, so no stored
   text hides a second message. */
long tc_db_tag_text_guard_problems(
        const tc_db_tag_text_guard *guard);

#endif
