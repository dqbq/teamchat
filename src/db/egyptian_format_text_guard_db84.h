/* db egyptian-format-text
   guard module (db-84):
   read-only audit of the
   canonical TEXT columns for
   a stored egyptian format
   control, U+13430-U+1343F
   (EGYPTIAN HIEROGLYPH
   VERTICAL/HORIZONTAL
   JOINER, INSERT AT, OVERLAY
   MIDDLE and BEGIN/END
   SEGMENT, ENCLOSURE and
   WALLED ENCLOSURE). The
   sixteen are default-
   ignorable format controls
   for hieroglyph layout:
   outside it they
   render as nothing, carry
   no joining, shaping or
   presentation role in stored
   names, topics, tasks or
   bodies, and no reader can
   see or type them back, yet
   lookalike names stay
   distinct rows past the
   unique facet and bodies
   hide markers past readers
   and filters. A foreign
   writer or a bad import can
   store one today and doctor
   calls it healthy (not even
   the security-17 reserved-
   name check names 0x13430-
   0x1343f, and it never
   audits stored rows).
   Every
   earlier text facet passes
   one: stored as text
   (db-48), not '' (db-49),
   valid UTF-8 (db-50), no NUL
   (db-51), no C0/DEL byte
   (db-52), no C1 control
   (db-61), no bidi control
   (db-62), no Tags character
   (db-63), no noncharacter
   (db-64), no private-use
   code point (db-65), no
   zero-width format character
   (db-66), no line/paragraph
   separator (db-67), no
   replacement character
   (db-69), no invisible
   operator (db-71), no
   deprecated format character
   (db-72), no object
   replacement character
   (db-73), no soft hyphen
   (db-74), no grapheme joiner
   (db-75), no unassigned
   Specials code point (db-79),
   no unassigned format code
   point (db-80), no shorthand
   format control (db-81) and
   no musical format control
   (db-82), while
   unique, notnull,
   declaration, integrity, FK
   and orphan facets all pass.
   This module reads each
   present TEXT value by byte
   length and refuses the
   exact UTF-8 encodings
   F0 93 90 B0 to F0 93 90 BF.
   It only reports; it never
   creates, deletes, or
   repairs. Caller owns the
   handle. Scope is present
   text values only: NULL is
   an absence for the notnull/
   default verdicts, a blob is
   db-48's, an invalid or
   truncated UTF-8 sequence
   such as a trailing
   F0 93 90 is db-50's (the
   refused quads are
   themselves valid UTF-8, so
   the two verdicts never
   share a value), and each
   earlier text facet keeps
   its own code points. The
   neighbours stay clean on
   purpose: U+1342F visible
   hieroglyph and U+13440
   combining modifier past
   the range, U+1D173 musical
   format (db-82), U+1BCA0
   shorthand format (db-81),
   U+20AC euro sign, U+00A0
   no-break space, tab/LF/CR
   whitespace db-52 allows,
   Bangla text and ordinary
   emoji are not this verdict.
   Members has no TEXT column,
   and messages.reply_to is
   not read at all (NULL there
   is the legacy opener
   spelling db-13 pins
   healthy). Held db-68
   annotation, held db-70
   Hangul filler and held
   db-77/db-78 and held db-83
   are not duplicated. */
#ifndef TC_DB_EGYPTIAN_FORMAT_TEXT_GUARD_DB84_H
#define TC_DB_EGYPTIAN_FORMAT_TEXT_GUARD_DB84_H
#include <sqlite3.h>

/* Return codes for
   tc_db_egyptian_format_text_guard_check. */
#define TC_DB_EGYPTIAN_FORMAT_TEXT_GUARD_OK 0
#define TC_DB_EGYPTIAN_FORMAT_TEXT_GUARD_EINVAL (-1)
#define TC_DB_EGYPTIAN_FORMAT_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   unassigned-format guard there
   is no PRESENT: the expected
   state is an absence, spelled
   CLEAN so an operator never
   reads "present" as good news
   about egyptian format
   text. */
#define TC_DB_EGYPTIAN_FORMAT_TEXT_CLEAN 1
#define TC_DB_EGYPTIAN_FORMAT_TEXT_MISSING 0
#define TC_DB_EGYPTIAN_FORMAT_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds an egyptian
   format control. WRONG is
   a view, a table missing a
   readable TEXT column (the table
   guard's verdict to name,
   reported here so doctor never
   reads it clean), or a row
   holding U+13430-U+1343F in a
   TEXT column. MISSING is no object
   with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_egyptian_format_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_egyptian_format_text_guard_check(
        sqlite3 *db,
        tc_db_egyptian_format_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds
   a egyptian format control,
   so no stored value hides a
   marker no reader can see or
   type back. */
long tc_db_egyptian_format_text_guard_problems(
        const tc_db_egyptian_format_text_guard *guard);

#endif
