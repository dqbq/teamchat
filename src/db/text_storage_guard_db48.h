/* db text-storage guard module
   (db-48): read-only storage-class
   audit of the canonical TEXT
   columns. db.c declares eleven of
   them -- agents name/role/created,
   rooms name/topic/created, tasks
   task/status/created, messages
   body/created -- and every write
   this binary makes binds text, so
   readers hand the values to
   sqlite3_column_text and print or
   JSON-escape them as strings. But
   the tables are not STRICT (the
   strict guard, db-26, keeps them
   that way), so ordinary affinity
   applies: a BLOB bound by a
   foreign writer is never converted
   and is stored as a blob in a TEXT
   column, byte for byte. No other
   guard reads stored values' types:
   the table/notnull/unique/default
   guards read declarations, which a
   blob satisfies (it is not NULL and
   compares distinct), integrity and
   FK checks pass, the orphan audit
   joins on integer ids, the
   encoding guard (db-34) reads the
   database encoding pragma, not a
   value, and db-47 reads id values
   only. So a database whose agent
   name, room topic, task status or
   message body is a blob -- invalid
   UTF-8 a text reader must guess at
   -- passes every facet while
   doctor calls it healthy. SQLite
   exposes the fact directly:
   typeof(col) per canonical TEXT
   column, no stored-text scan. It
   only reports; it never creates,
   deletes, or repairs. Caller owns
   the handle. Scope is present
   values only: NULL is an absence,
   not a wrong storage class, and
   stays with the notnull/default
   declaration verdicts, so a NULL
   created/status is clean here.
   Integer reference columns are out
   of scope: a non-integer room_id/
   agent_id/reply_to is the FK,
   orphan and reply audits' verdict,
   and naming it here would
   double-count one fault. Members
   has no TEXT column. */
#ifndef TC_DB_TEXT_STORAGE_GUARD_DB48_H
#define TC_DB_TEXT_STORAGE_GUARD_DB48_H
#include <sqlite3.h>

/* Return codes for
   tc_db_text_storage_guard_check. */
#define TC_DB_TEXT_STORAGE_GUARD_OK 0
#define TC_DB_TEXT_STORAGE_GUARD_EINVAL (-1)
#define TC_DB_TEXT_STORAGE_GUARD_ESQLITE (-2)

/* Per-table verdicts. Like the
   nonpositive-id guard there is no
   PRESENT: the expected state is an
   absence, spelled CLEAN so an
   operator never reads "present" as
   good news about a blob db.c never
   binds. */
#define TC_DB_TEXT_STORAGE_CLEAN 1
#define TC_DB_TEXT_STORAGE_MISSING 0
#define TC_DB_TEXT_STORAGE_WRONG (-1)

/* Verdict for each canonical table
   carrying TEXT columns. CLEAN
   means every present value in its
   TEXT columns has text storage
   class. WRONG is a view, a table
   missing a readable TEXT column
   (the table guard's verdict to
   name, reported here so doctor
   never reads it clean), or a row
   holding a blob/integer/real in a
   TEXT column. MISSING is no object
   with that name. */
typedef struct {
    int agents;
    int rooms;
    int tasks;
    int messages;
} tc_db_text_storage_guard;

/* Fill *out with the verdicts. *out
   is zeroed first, so on failure
   every table reads MISSING rather
   than stale data. A database
   missing the tables entirely
   reports all MISSING, not an
   error. Read-only. */
int tc_db_text_storage_guard_check(
        sqlite3 *db,
        tc_db_text_storage_guard *out);

/* Count of tables not CLEAN, or -1
   when guard is NULL. Zero means
   every present TEXT value is
   stored as text, as db.c binds. */
long tc_db_text_storage_guard_problems(
        const tc_db_text_storage_guard *guard);

#endif
