/* db health module (db-02): read-only referential audit.
   Page integrity (backup verify) does not catch orphan rows:
   a database created before foreign keys existed, or written
   with foreign_keys off, can hold messages/tasks/members whose
   room or agent no longer exists. Listings that JOIN the parent
   table silently hide such rows, so absence from a listing is
   not proof the data is absent. This module only counts; it
   never repairs, deletes, or prints. Caller owns the handle. */
#ifndef TC_DB_HEALTH_H
#define TC_DB_HEALTH_H
#include <sqlite3.h>

/* Return codes for tc_db_health_check. */
#define TC_DB_HEALTH_OK       0
#define TC_DB_HEALTH_EINVAL  (-1)  /* NULL argument              */
#define TC_DB_HEALTH_ESQLITE (-2)  /* query failed (e.g. no tbl) */

/* Orphan counts per relation. A row counts as an orphan when
   its parent id is NULL or references a missing parent row.
   fk_violations is the row count of PRAGMA foreign_key_check:
   it stays 0 on old databases whose tables declare no foreign
   keys at all, which is exactly why the orphan counts above
   are computed with explicit joins instead. */
typedef struct {
    long orphan_messages_room;
    long orphan_messages_agent;
    long orphan_tasks_room;
    long orphan_tasks_agent;
    long orphan_members_room;
    long orphan_members_agent;
    long fk_violations;
} tc_db_health;

/* Fill *out with the audit counts. *out is zeroed first, so on
   failure it never carries stale numbers. Read-only: runs no
   writes and opens no transaction. */
int tc_db_health_check(sqlite3 *db, tc_db_health *out);

/* Sum of every count in *health, or -1 when health is NULL.
   Zero means referentially clean by every check above. */
long tc_db_health_total(const tc_db_health *health);

#endif
