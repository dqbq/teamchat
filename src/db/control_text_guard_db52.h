/* db control-text guard module
   (db-52): read-only control-byte
   audit of the canonical TEXT
   columns. db.c declares eleven
   of them -- agents
   name/role/created, rooms
   name/topic/created, tasks
   task/status/created, messages
   body/created -- and the post
   edge canonicalises every byte
   below 0x20 and DEL to a space
   before storage, so no value
   it stores can carry a C0
   control or DEL at all. But
   the tables are
   not STRICT and SQLite TEXT
   values may hold any code
   point: a foreign writer can
   store 'alice'||char(27)||'[31m'
   as an agent name, and typeof
   still reports 'text' (db-48
   clean), it is not '' (db-49
   clean), ESC is valid UTF-8
   (db-50 clean) and it holds no
   NUL (db-51 clean), while
   unique, notnull, declaration,
   integrity, FK and orphan
   facets all pass. Doctor calls
   the database healthy while
   every terminal, log and room
   reader echoes the raw escape
   sequence, so a stored name
   can repaint or spoof the
   lines around it and no caller
   can type it back for a lookup.
   This module reads each present
   TEXT value by byte length and
   refuses any holding a C0
   control other than tab, LF or
   CR, or a DEL byte. It only
   reports; it never creates,
   deletes, or repairs. Caller
   owns the handle. Scope is
   present text values only:
   NULL is an absence for the
   notnull/default verdicts, a
   blob/integer/real is db-48's
   storage-class verdict, '' is
   db-49's verdict, invalid
   UTF-8 is db-50's and a NUL
   byte is db-51's, so all are
   clean here. Members has no
   TEXT column. */
#ifndef TC_DB_CONTROL_TEXT_GUARD_DB52_H
#define TC_DB_CONTROL_TEXT_GUARD_DB52_H
#include <sqlite3.h>

/* Return codes for
   tc_db_control_text_guard_check. */
#define TC_DB_CONTROL_TEXT_GUARD_OK 0
#define TC_DB_CONTROL_TEXT_GUARD_EINVAL (-1)
#define TC_DB_CONTROL_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   nul-text guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so
   an operator never reads
   "present" as good news about
   bytes no write edge admits. */
#define TC_DB_CONTROL_TEXT_CLEAN 1
#define TC_DB_CONTROL_TEXT_MISSING 0
#define TC_DB_CONTROL_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means no present text value
   in its TEXT columns holds a
   refused control byte. WRONG
   is a view, a table missing a
   readable TEXT column (the
   table guard's verdict to
   name, reported here so doctor
   never reads it clean), or a
   row holding a refused control
   byte in a TEXT column.
   MISSING is no object with
   that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_control_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING
   rather than stale data. A
   database missing the tables
   entirely reports all MISSING,
   not an error. Read-only. */
int tc_db_control_text_guard_check(
        sqlite3 *db,
        tc_db_control_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   no present TEXT value holds a
   refused control byte, so no
   reader echoes a raw escape
   sequence from stored text. */
long tc_db_control_text_guard_problems(
        const tc_db_control_text_guard *guard);

#endif
