/* db index guard module (db-01): read-only required-index audit.
   db.c creates the schema indexes with CREATE INDEX IF NOT EXISTS,
   which silently keeps a pre-existing index of the same name even
   when its columns are wrong, and never notices an index dropped
   from an old database. The room listings then fall back to full
   table scans (or, for a UNIQUE impostor, inserts start failing)
   with no error anywhere. Following db-02's health audit, this
   module only reports; it never creates, drops, or repairs.
   Caller owns the handle. */
#ifndef TC_DB_INDEX_GUARD_H
#define TC_DB_INDEX_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_index_guard_check. */
#define TC_DB_INDEX_GUARD_OK       0
#define TC_DB_INDEX_GUARD_EINVAL  (-1)  /* NULL argument        */
#define TC_DB_INDEX_GUARD_ESQLITE (-2)  /* pragma query failed  */

/* Per-index verdicts. */
#define TC_DB_INDEX_PRESENT  1  /* exists, non-unique, exact columns */
#define TC_DB_INDEX_MISSING  0  /* no index with that name           */
#define TC_DB_INDEX_WRONG   (-1) /* exists but unique or wrong cols  */

/* Verdict for each index db.c is responsible for creating:
   idx_messages_room  ON messages(room_id,id)
   idx_tasks_room     ON tasks(room_id,id)
   idx_members_agent  ON members(agent_id) */
typedef struct {
    int messages_room;
    int tasks_room;
    int members_agent;
} tc_db_index_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every index reads MISSING rather than stale data.
   A database missing the tables entirely reports all MISSING,
   not an error: the guard answers "are the indexes right",
   and absent tables mean they are not. Read-only. */
int tc_db_index_guard_check(sqlite3 *db, tc_db_index_guard *out);

/* Count of indexes not PRESENT, or -1 when guard is NULL.
   Zero means every required index is exactly as db.c intends. */
long tc_db_index_guard_problems(const tc_db_index_guard *guard);

#endif
