/* db not-null guard module (db-05): read-only required-column
   audit. db.c declares four payload columns NOT NULL --
   agents.role, rooms.topic, tasks.task, messages.body -- but
   CREATE TABLE IF NOT EXISTS silently keeps a pre-existing
   table declared without them. The table guard checks only
   column name/type/pk, the unique guard owns the name columns'
   UNIQUE NOT NULL pair, and the default guard owns declared
   defaults, so none of them names a table where a NULL role,
   topic, task, or body can land; listings and line formatting
   then carry that NULL downstream with nothing naming the
   cause. This module only reports; it never creates, alters,
   or repairs. Caller owns the handle. */
#ifndef TC_DB_NOTNULL_GUARD_H
#define TC_DB_NOTNULL_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_notnull_guard_check. */
#define TC_DB_NOTNULL_GUARD_OK       0
#define TC_DB_NOTNULL_GUARD_EINVAL  (-1)  /* NULL argument        */
#define TC_DB_NOTNULL_GUARD_ESQLITE (-2)  /* pragma query failed  */

/* Per-column verdicts. */
#define TC_DB_NOTNULL_PRESENT  1  /* table, column NOT NULL exact */
#define TC_DB_NOTNULL_MISSING  0  /* no object with that name     */
#define TC_DB_NOTNULL_WRONG   (-1) /* view, column absent/nullable */

/* Verdict for each payload column db.c declares NOT NULL.
   PRESENT means a real table whose PRAGMA table_info row for
   the column reports notnull=1. The name columns are not
   repeated here: their NOT NULL is half of the identity pair
   the unique guard already audits. members.room_id/agent_id
   are deliberately absent too: db.c declares them only through
   the composite primary key, which table_info reports with
   notnull=0, so auditing them would flag every healthy
   database db.c itself creates. */
typedef struct {
    int agents_role;
    int rooms_topic;
    int tasks_task;
    int messages_body;
} tc_db_notnull_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every column reads MISSING rather than stale data.
   A database missing the tables entirely reports all MISSING,
   not an error: the guard answers "are the required columns
   required", and absent tables mean they are not. Read-only. */
int tc_db_notnull_guard_check(sqlite3 *db,
                              tc_db_notnull_guard *out);

/* Count of columns not PRESENT, or -1 when guard is NULL.
   Zero means every declared NOT NULL is exactly as db.c
   intends. */
long tc_db_notnull_guard_problems(const tc_db_notnull_guard *guard);

#endif
