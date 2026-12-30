/* db c1-text guard module
   (db-61): read-only audit of the
   canonical TEXT columns for a
   stored C1 control, U+0080 to
   U+009F. The control-text guard
   (db-52) refuses a C0 byte other
   than tab, LF or CR, and DEL, by
   scanning stored bytes -- but a
   C1 control encodes in UTF-8 as
   the two bytes C2 80..C2 9F, so
   its byte scan reads both bytes
   as ordinary UTF-8 payload and
   passes. U+009B is CSI, the
   single-character form of ESC [,
   and U+0085 is NEL, a line break
   no reader here splits on: a
   foreign writer can store
   'alice'||char(155)||'31m' as an
   agent name and typeof still
   reports 'text' (db-48 clean), it
   is not '' (db-49 clean), the
   encoding is valid UTF-8 (db-50
   clean), it holds no NUL (db-51
   clean) and no C0/DEL byte
   (db-52 clean), while unique,
   notnull, declaration, integrity,
   FK and orphan facets all pass.
   Doctor calls the database
   healthy while every terminal,
   log and room reader echoes the
   raw C1 sequence, so a stored
   name can repaint or spoof the
   lines around it and no caller
   can type it back for a lookup.
   This module reads each present
   TEXT value by byte length and
   refuses the exact two-byte
   encoding of U+0080..U+009F. It
   only reports; it never creates,
   deletes, or repairs. Caller owns
   the handle. Scope is present
   text values only: NULL is an
   absence for the notnull/default
   verdicts, a blob is db-48's, an
   invalid UTF-8 sequence is
   db-50's (the refused pair is
   itself valid UTF-8, so the two
   verdicts never share a value),
   C0/DEL is db-52's, and
   U+00A0..U+00BF -- the same C2
   lead byte with a continuation
   from A0 up, NBSP included --
   is ordinary text and stays
   clean. Members has no TEXT
   column, and messages.reply_to
   is not read at all (NULL there
   is the legacy opener spelling
   db-13 pins healthy). */
#ifndef TC_DB_C1_TEXT_GUARD_DB61_H
#define TC_DB_C1_TEXT_GUARD_DB61_H
#include <sqlite3.h>

/* Return codes for
   tc_db_c1_text_guard_check. */
#define TC_DB_C1_TEXT_GUARD_OK 0
#define TC_DB_C1_TEXT_GUARD_EINVAL (-1)
#define TC_DB_C1_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   control-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about a C1 control
   no reader should echo. */
#define TC_DB_C1_TEXT_CLEAN 1
#define TC_DB_C1_TEXT_MISSING 0
#define TC_DB_C1_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present TEXT value in
   that table holds a C1 control.
   WRONG is a view, a table missing
   a readable TEXT column (the
   table guard's verdict to name,
   reported here so doctor never
   reads it clean), or a row
   holding a C1 control in a TEXT
   column. MISSING is no object
   with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_c1_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_c1_text_guard_check(
        sqlite3 *db,
        tc_db_c1_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   C1 control, so no reader echoes
   a raw CSI/NEL sequence from
   stored text. */
long tc_db_c1_text_guard_problems(
        const tc_db_c1_text_guard *guard);

#endif
