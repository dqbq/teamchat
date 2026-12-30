/* db null-default guard module
   (db-59): read-only audit of
   tasks.status for a stored
   NULL. db.c stamps status
   only by its DEFAULT
   'assigned' (the task-status
   command and server order
   marker write vocabulary
   words) and no write edge
   sets it NULL, so a row
   teamchat itself writes always
   carries a status word. But
   status is declared nullable
   (extra-notnull db-45 refuses
   tightening it) and an
   explicit NULL beats a
   DEFAULT: a foreign writer
   can store status=NULL and
   every facet before this one
   passes -- the default guard
   reads only the declared
   dflt_value, the notnull
   guard scopes role, topic,
   task and body, task status
   db-54 skips a NULL deferring
   to verdicts that never read
   the stored value, and text
   storage db-48 allows typeof
   null, while integrity, FK,
   orphan, unique, table and
   null-created facets pass.
   Doctor calls the database
   healthy while readers
   COALESCE the status to
   'assigned', so a task with
   no state reads assigned.
   This module counts
   status IS NULL and refuses
   any. It only reports; it
   never creates, deletes, or
   repairs. Caller owns the
   handle. Scope is the stored
   NULL alone: a status word
   outside the vocabulary is
   db-54's verdict, a
   blob/integer/real status is
   db-48's storage-class
   verdict, and created NULL is
   db-58's, so all are skipped
   here. messages.reply_to is
   deliberately not scoped: a
   NULL reply_to is the legacy
   opener spelling db-13 pins
   healthy, unlike status,
   which has no NULL spelling
   in any reader or test. */
#ifndef TC_DB_NULL_DEFAULT_GUARD_DB59_H
#define TC_DB_NULL_DEFAULT_GUARD_DB59_H
#include <sqlite3.h>

/* Return codes for
   tc_db_null_default_guard_check. */
#define TC_DB_NULL_DEFAULT_GUARD_OK 0
#define TC_DB_NULL_DEFAULT_GUARD_EINVAL (-1)
#define TC_DB_NULL_DEFAULT_GUARD_ESQLITE (-2)

/* Verdict values. Like the
   null-created guard there is
   no PRESENT: the expected
   state is an absence, spelled
   CLEAN so an operator never
   reads "present" as good news
   about a task with no state. */
#define TC_DB_NULL_DEFAULT_CLEAN 1
#define TC_DB_NULL_DEFAULT_MISSING 0
#define TC_DB_NULL_DEFAULT_WRONG (-1)

/* CLEAN means no task stores
   status NULL. WRONG is a
   view, a tasks table missing
   a readable status column
   (the table guard's verdict
   to name, reported here so
   doctor never reads it
   clean), or a task whose
   status is NULL. MISSING is
   no object named tasks. */
typedef struct {
    int tasks_status;
} tc_db_null_default_guard;

/* Fill *out with the verdict.
   *out is zeroed first, so on
   failure it reads MISSING
   rather than stale data. A
   database missing tasks
   entirely reports MISSING,
   not an error. Read-only. */
int tc_db_null_default_guard_check(
        sqlite3 *db,
        tc_db_null_default_guard *out);

/* 1 when tasks_status is not
   CLEAN, 0 when it is, or -1
   when guard is NULL. Zero
   means every task carries a
   status, so state readings
   stay honest. */
long tc_db_null_default_guard_problems(
        const tc_db_null_default_guard *guard);

#endif
