/* db utf8-text guard module
   (db-50): read-only UTF-8 audit
   of the canonical TEXT columns.
   db.c declares eleven of them --
   agents name/role/created, rooms
   name/topic/created, tasks
   task/status/created, messages
   body/created -- in a database
   whose encoding pragma the
   encoding guard (db-34) pins to
   UTF-8, and every write this
   binary makes binds C strings
   its callers already hold as
   text. But the tables are not
   STRICT, and SQLite never
   validates the bytes of a TEXT
   value: a foreign writer can
   store CAST(x'ff' AS TEXT), an
   overlong form, a UTF-16
   surrogate or a truncated
   sequence, and typeof still
   reports 'text'. So the
   text-storage guard (db-48),
   which reads storage class
   only, calls it clean; the
   empty-payload guard (db-49)
   reads col='' only; the
   declaration guards read the
   schema; integrity, FK and
   orphan facets join on integer
   ids. Doctor calls the database
   healthy while every reader
   that prints or JSON-escapes
   the value emits bytes that are
   not the UTF-8 the encoding
   pragma promises, and a name
   holding them is unreachable by
   any lookup a caller can type.
   This module reads each present
   TEXT value's bytes and checks
   them against RFC 3629: no
   overlong form, no surrogate,
   nothing past U+10FFFF, no
   stray continuation or
   truncated sequence. It only
   reports; it never creates,
   deletes, or repairs. Caller
   owns the handle. Scope is
   present text values only: NULL
   is an absence for the
   notnull/default verdicts, a
   blob/integer/real is db-48's
   storage-class verdict, and ''
   is valid UTF-8 whose emptiness
   is db-49's verdict, so all
   three are clean here. Members
   has no TEXT column. */
#ifndef TC_DB_UTF8_TEXT_GUARD_DB50_H
#define TC_DB_UTF8_TEXT_GUARD_DB50_H
#include <sqlite3.h>

/* Return codes for
   tc_db_utf8_text_guard_check. */
#define TC_DB_UTF8_TEXT_GUARD_OK 0
#define TC_DB_UTF8_TEXT_GUARD_EINVAL (-1)
#define TC_DB_UTF8_TEXT_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   empty-payload guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about bytes no
   write edge admits. */
#define TC_DB_UTF8_TEXT_CLEAN 1
#define TC_DB_UTF8_TEXT_MISSING 0
#define TC_DB_UTF8_TEXT_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means every present text value
   in its TEXT columns is valid
   UTF-8. WRONG is a view, a table
   missing a readable TEXT column
   (the table guard's verdict to
   name, reported here so doctor
   never reads it clean), or a row
   holding invalid UTF-8 in a TEXT
   column. MISSING is no object
   with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_utf8_text_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING rather
   than stale data. A database
   missing the tables entirely
   reports all MISSING, not an
   error. Read-only. */
int tc_db_utf8_text_guard_check(
        sqlite3 *db,
        tc_db_utf8_text_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   every present TEXT value is
   valid UTF-8, as the encoding
   pragma promises. */
long tc_db_utf8_text_guard_problems(
        const tc_db_utf8_text_guard *guard);

#endif
