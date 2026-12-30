/* db task-status guard module
   (db-54): read-only audit of the
   tasks.status column. The stored
   vocabulary is closed: the schema
   default stamps 'assigned', the
   task-status command moves a task
   only through 'working',
   'blocked' or 'done', the server
   stamps 'order' as the kind
   marker on an owner order, and
   the page badge reads 'received'
   as the same received-order
   state. No write edge stores any
   other spelling. But status
   carries no CHECK and the table
   is not STRICT: a foreign writer
   can store 'banana', 'DONE' or
   ' done', and typeof still
   reports 'text' (db-48 clean), it
   is not '' (db-49 clean), it is
   valid UTF-8 (db-50 clean), holds
   no NUL (db-51 clean), no C0/DEL
   control (db-52 clean) and its
   created stamp parses (db-53
   clean), while integrity, FK,
   orphan, unique and notnull
   facets all pass. Doctor calls
   the database healthy while the
   page badge falls back to the raw
   word, status buckets silently
   split, and no command can move
   the row through a known state.
   This module reads each present
   TEXT status value by byte length
   and refuses any spelling outside
   the closed vocabulary above. It
   only reports; it never creates,
   deletes, or repairs. Caller owns
   the handle. Scope is present
   text values only: NULL is an
   absence for the notnull/default
   verdicts and a blob/integer/real
   is the db-48 storage-class
   verdict, so both are clean here.
   Empty text is db-49's verdict,
   but '' is also outside the
   vocabulary, so it reads WRONG
   here too rather than clean. */
#ifndef TC_DB_TASK_STATUS_GUARD_DB54_H
#define TC_DB_TASK_STATUS_GUARD_DB54_H
#include <sqlite3.h>

/* Return codes for
   tc_db_task_status_guard_check. */
#define TC_DB_TASK_STATUS_GUARD_OK 0
#define TC_DB_TASK_STATUS_GUARD_EINVAL (-1)
#define TC_DB_TASK_STATUS_GUARD_ESQLITE (-2)

/* The tasks verdict. Like the
   created-stamp guard there is no
   PRESENT: the expected state is
   an absence, spelled CLEAN so an
   operator never reads "present"
   as good news about a status no
   reader recognises. */
#define TC_DB_TASK_STATUS_CLEAN 1
#define TC_DB_TASK_STATUS_MISSING 0
#define TC_DB_TASK_STATUS_WRONG (-1)

/* Verdict for the tasks table, the
   only table carrying a status
   column. CLEAN means every
   present text status value is one
   of assigned, working, blocked,
   done, order or received. WRONG
   is a view, a table missing a
   readable status column (the
   table guard's verdict to name,
   reported here so doctor never
   reads it clean), or a row whose
   status text is outside that
   vocabulary. MISSING is no object
   named tasks. */
typedef struct {
    int tasks;
} tc_db_task_status_guard;

/* Fill *out with the verdict. *out
   is zeroed first, so on failure
   tasks reads MISSING rather than
   stale data. A database missing
   tasks entirely reports MISSING,
   not an error. Read-only. */
int tc_db_task_status_guard_check(
        sqlite3 *db,
        tc_db_task_status_guard *out);

/* Count of tables not CLEAN (0 or
   1), or -1 when guard is NULL.
   Zero means every present status
   is a spelling readers recognise,
   so no row hides in a bucket no
   command or badge knows. */
long tc_db_task_status_guard_problems(
        const tc_db_task_status_guard *guard);

#endif
