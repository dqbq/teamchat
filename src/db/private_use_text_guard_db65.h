/* db private-use-text guard
   module (db-65): read-only audit
   of the canonical TEXT columns
   for a stored Unicode private-use
   code point: U+E000..U+F8FF,
   U+F0000..U+FFFFD and
   U+100000..U+10FFFD. Private-use
   areas carry no standard meaning
   at all -- any glyph is a private
   agreement between one writer and
   one font (icon fonts are the
   usual leak), so text meant to be
   read back by every reader never
   stores one. Every earlier text
   facet passes one: it is stored
   as text (db-48), is not ''
   (db-49), is valid UTF-8 (db-50),
   holds no NUL (db-51), no C0/DEL
   byte (db-52), no C1 control
   (db-61), no bidi control
   (db-62), no Tags character
   (db-63) and no noncharacter
   (db-64, which left U+E000 a
   clean neighbour), while unique,
   notnull, declaration, integrity,
   FK and orphan facets all pass.
   Yet a foreign writer can store a
   name or body carrying a code
   point each reader renders as
   blank, a box, or an unrelated
   icon glyph, and no reader can
   type back for a lookup: two
   stored names that look alike
   are distinct rows, and a body
   can hide markers in code points
   whose meaning only the writer's
   font knows. Doctor called it
   healthy. This module reads each
   present TEXT value by byte
   length and refuses the exact
   UTF-8 encodings EE 80 80..EF
   A3 BF, F3 B0 80 80..F3 BF BF
   BD and F4 80 80 80..F4 8F BF
   BD. It only reports; it never
   creates, deletes, or repairs.
   Caller owns the handle. Scope
   is present text values only:
   NULL is an absence for the
   notnull/default verdicts, a
   blob is db-48's, an invalid
   UTF-8 sequence is db-50's (the
   refused encodings are
   themselves valid UTF-8, so the
   two verdicts never share a
   value), C0/DEL is db-52's, C1
   is db-61's, bidi is db-62's,
   Tags is db-63's and a
   noncharacter is db-64's -- the
   plane endings U+FFFE/U+FFFF,
   U+FFFFE/U+FFFFF and
   U+10FFFE/U+10FFFF sit just
   past the private-use ranges
   and stay that verdict, never
   this one. The neighbours stay
   clean on purpose: U+D7FF just
   below U+E000 (the surrogate
   block between them is db-50's
   invalid encoding), U+F900 just
   past U+F8FF, U+FDCF/U+FFFD,
   tag U+E0001, variation-selector
   supplement U+E0100 that emoji
   presentation needs, unassigned
   U+EFFFF just below U+F0000,
   and ordinary emoji are not
   this verdict. Members has no
   TEXT column, and
   messages.reply_to is not read
   at all (NULL there is the
   legacy opener spelling db-13
   pins healthy). */
#ifndef TC_DB_PRIVATE_USE_TEXT_GUARD_DB65_H
#define TC_DB_PRIVATE_USE_TEXT_GUARD_DB65_H
#include <sqlite3.h>

/* Return codes for
   tc_db_private_use_text_guard_check. */
#define TC_DB_PRIVATE_USE_TEXT_GUARD_OK 0
#define TC_DB_PRIVATE_USE_TEXT_GUARD_EINVAL (-1)
#define TC_DB_PRIVATE_USE_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   noncharacter-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about a code point
   no reader can render. */
#define TC_DB_PRIVATE_USE_TEXT_CLEAN 1
#define TC_DB_PRIVATE_USE_TEXT_MISSING 0
#define TC_DB_PRIVATE_USE_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds a
   private-use code point.
   WRONG is a view, a
   table missing a readable TEXT
   column (the table guard's
   verdict to name, reported here
   so doctor never reads it clean),
   or a row holding a
   private-use code point in a
   TEXT column.
   MISSING is no object with that
   name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_private_use_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_private_use_text_guard_check(
        sqlite3 *db,
        tc_db_private_use_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   private-use code point, so
   every stored code point has a
   standard meaning a reader can
   in principle render. */
long tc_db_private_use_text_guard_problems(
        const tc_db_private_use_text_guard *guard);

#endif
