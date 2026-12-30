/* db default guard module (db-04): read-only column-default audit.
   db.c relies on six declared defaults: created defaults to
   CURRENT_TIMESTAMP on agents/rooms/tasks/messages, tasks.status
   to 'assigned', and messages.reply_to (the migration column) to
   0. CREATE TABLE IF NOT EXISTS silently keeps a pre-existing
   table declared without them, and the table guard checks only
   column name/type/pk -- so a hand-edited database can insert
   NULL timestamps, a NULL status, or a NULL reply_to while every
   other guard reads clean, and ordering/threading then break
   downstream with nothing naming the cause. This module only
   reports; it never creates, alters, or repairs. Caller owns
   the handle. */
#ifndef TC_DB_DEFAULT_GUARD_H
#define TC_DB_DEFAULT_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_default_guard_check. */
#define TC_DB_DEFAULT_GUARD_OK       0
#define TC_DB_DEFAULT_GUARD_EINVAL  (-1)  /* NULL argument        */
#define TC_DB_DEFAULT_GUARD_ESQLITE (-2)  /* pragma query failed  */

/* Per-column verdicts. */
#define TC_DB_DEFAULT_PRESENT  1  /* table, default exact        */
#define TC_DB_DEFAULT_MISSING  0  /* no object with that name    */
#define TC_DB_DEFAULT_WRONG   (-1) /* view, column/default differs */

/* Verdict for each column db.c gives a default. PRESENT means a
   real table whose PRAGMA table_info dflt_value is exactly the
   expression db.c declares: CURRENT_TIMESTAMP, 'assigned'
   (quotes included, as SQLite reports it), or 0. No default at
   all (NULL dflt_value), a different literal, or a missing
   column reads WRONG, never PRESENT. */
typedef struct {
    int agents_created;
    int rooms_created;
    int tasks_status;
    int tasks_created;
    int messages_created;
    int messages_reply_to;
} tc_db_default_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every column reads MISSING rather than stale data.
   A database missing the tables entirely reports all MISSING,
   not an error: the guard answers "are the defaults right",
   and absent tables mean they are not. Read-only. */
int tc_db_default_guard_check(sqlite3 *db, tc_db_default_guard *out);

/* Count of columns not PRESENT, or -1 when guard is NULL.
   Zero means every declared default is exactly as db.c intends. */
long tc_db_default_guard_problems(const tc_db_default_guard *guard);

#endif
