/* db health module (db-02): see health.h. */
#include "health.h"
#include <stddef.h>
#include <string.h>

/* One orphan count from a fixed literal query: child rows whose
   parent join misses. LEFT JOIN also misses on a NULL parent
   id, as documented in the header. No identifier is ever taken
   from caller input. */
static int count_orphans(sqlite3 *db, const char *sql, long *out) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_HEALTH_ESQLITE;
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW)
        *out = (long)sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    return rc == SQLITE_ROW ? TC_DB_HEALTH_OK : TC_DB_HEALTH_ESQLITE;
}

static int count_fk_violations(sqlite3 *db, long *out) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, "PRAGMA foreign_key_check",
                           -1, &st, NULL) != SQLITE_OK)
        return TC_DB_HEALTH_ESQLITE;
    long n = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) n++;
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_HEALTH_ESQLITE;
    *out = n;
    return TC_DB_HEALTH_OK;
}

int tc_db_health_check(sqlite3 *db, tc_db_health *out) {
    if (!db || !out) return TC_DB_HEALTH_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *sql;
        size_t field_offset;
    } checks[] = {
        { "SELECT COUNT(*) FROM messages c"
          " LEFT JOIN rooms p ON p.id=c.room_id"
          " WHERE p.id IS NULL",
          offsetof(tc_db_health, orphan_messages_room) },
        { "SELECT COUNT(*) FROM messages c"
          " LEFT JOIN agents p ON p.id=c.agent_id"
          " WHERE p.id IS NULL",
          offsetof(tc_db_health, orphan_messages_agent) },
        { "SELECT COUNT(*) FROM tasks c"
          " LEFT JOIN rooms p ON p.id=c.room_id"
          " WHERE p.id IS NULL",
          offsetof(tc_db_health, orphan_tasks_room) },
        { "SELECT COUNT(*) FROM tasks c"
          " LEFT JOIN agents p ON p.id=c.agent_id"
          " WHERE p.id IS NULL",
          offsetof(tc_db_health, orphan_tasks_agent) },
        { "SELECT COUNT(*) FROM members c"
          " LEFT JOIN rooms p ON p.id=c.room_id"
          " WHERE p.id IS NULL",
          offsetof(tc_db_health, orphan_members_room) },
        { "SELECT COUNT(*) FROM members c"
          " LEFT JOIN agents p ON p.id=c.agent_id"
          " WHERE p.id IS NULL",
          offsetof(tc_db_health, orphan_members_agent) },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        long *field = (long *)((char *)out + checks[i].field_offset);
        if (count_orphans(db, checks[i].sql, field)
                != TC_DB_HEALTH_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_HEALTH_ESQLITE;
        }
    }
    if (count_fk_violations(db, &out->fk_violations)
            != TC_DB_HEALTH_OK) {
        memset(out, 0, sizeof *out);
        return TC_DB_HEALTH_ESQLITE;
    }
    return TC_DB_HEALTH_OK;
}

long tc_db_health_total(const tc_db_health *health) {
    if (!health) return -1;
    return health->orphan_messages_room
         + health->orphan_messages_agent
         + health->orphan_tasks_room
         + health->orphan_tasks_agent
         + health->orphan_members_room
         + health->orphan_members_agent
         + health->fk_violations;
}
