/* db table guard module (db-01): read-only required-table audit.
   db.c creates the schema with CREATE TABLE IF NOT EXISTS, which
   silently keeps a pre-existing table (or view) of the same name
   even when its columns are wrong, and its only migration check
   is messages.reply_to. A legacy or hand-edited database missing
   a column the code selects then fails later as scattered storage
   errors, with nothing naming the table at fault. Following the
   index and pragma guards, this module only reports; it never
   creates, alters, or repairs. Caller owns the handle. */
#ifndef TC_DB_TABLE_GUARD_H
#define TC_DB_TABLE_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_table_guard_check. */
#define TC_DB_TABLE_GUARD_OK       0
#define TC_DB_TABLE_GUARD_EINVAL  (-1)  /* NULL argument        */
#define TC_DB_TABLE_GUARD_ESQLITE (-2)  /* pragma query failed  */

/* Per-table verdicts. */
#define TC_DB_TABLE_PRESENT  1  /* table, exact columns/types/pk */
#define TC_DB_TABLE_MISSING  0  /* no object with that name      */
#define TC_DB_TABLE_WRONG   (-1) /* view, or columns differ      */

/* Verdict for each table db.c is responsible for creating, with
   the exact column list (name, declared type, primary-key slot)
   of the current schema, messages.reply_to included: a database
   that has not run that migration reads WRONG, not PRESENT, so
   the guard cannot false-reassure on a pre-migration file. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_table_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every table reads MISSING rather than stale data.
   A database missing the tables entirely reports all MISSING,
   not an error: the guard answers "are the tables right", and
   absent tables mean they are not. Read-only. */
int tc_db_table_guard_check(sqlite3 *db, tc_db_table_guard *out);

/* Count of tables not PRESENT, or -1 when guard is NULL.
   Zero means every required table is exactly as db.c intends. */
long tc_db_table_guard_problems(const tc_db_table_guard *guard);

#endif
