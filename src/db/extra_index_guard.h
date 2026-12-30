/* db extra-index guard module (db-19): read-only
   unexpected-index audit. The index guard (db-01) proves
   the three indexes db.c creates are present and exact,
   but nothing audits indexes db.c never created: a
   hand-added UNIQUE index on messages(body), or an extra
   UNIQUE constraint minting an autoindex on agents(role),
   passes every facet guard while duplicate writes start
   failing as scattered constraint errors, and doctor
   calls the database healthy. CREATE TABLE/INDEX IF NOT
   EXISTS keeps such an index forever; nothing in the
   open path drops it. This module only reports; it never
   creates, drops, or repairs. Caller owns the handle.
   Disjoint from the index guard by construction: a
   missing or wrong-column required index is that guard's
   problem and is not double-counted here, so CLEAN means
   "no index beyond the ones db.c intends", not "every
   intended index is present". */
#ifndef TC_DB_EXTRA_INDEX_GUARD_H
#define TC_DB_EXTRA_INDEX_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_extra_index_guard_check. */
#define TC_DB_EXTRA_INDEX_GUARD_OK       0
#define TC_DB_EXTRA_INDEX_GUARD_EINVAL  (-1)  /* NULL arg    */
#define TC_DB_EXTRA_INDEX_GUARD_ESQLITE (-2)  /* query failed */

/* Per-table verdicts. Like the trigger guard there is no
   PRESENT: the expected state is an absence of surprises,
   spelled CLEAN so "present" never reads as good news
   about an index db.c did not create. */
#define TC_DB_EXTRA_INDEX_CLEAN   1  /* only intended indexes */
#define TC_DB_EXTRA_INDEX_MISSING 0  /* no object that name   */
#define TC_DB_EXTRA_INDEX_WRONG  (-1) /* view, or extra index */

/* Verdict for each table db.c is responsible for creating.
   Intended indexes: the name-UNIQUE autoindex on agents
   and rooms, the composite-PK autoindex plus
   idx_members_agent on members, idx_tasks_room on tasks,
   idx_messages_room on messages. Anything else on these
   tables -- created, UNIQUE-constraint, or PK autoindex,
   partial or expression included -- is WRONG. Indexes on
   unrelated tables are not this guard's concern. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_extra_index_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every table reads MISSING rather than stale data.
   A database missing the tables entirely reports all
   MISSING, not an error. Read-only. */
int tc_db_extra_index_guard_check(sqlite3 *db,
                                  tc_db_extra_index_guard *out);

/* Count of tables not CLEAN, or -1 when guard is NULL.
   Zero means no canonical table carries an extra index. */
long tc_db_extra_index_guard_problems(
    const tc_db_extra_index_guard *guard);

#endif
