/* db null-reference guard module
   (db-60): see
   null_reference_guard_db60.h. */
#include "null_reference_guard_db60.h"
#include <stddef.h>
#include <string.h>

/* All table names and count
   queries below are fixed
   literals from db.c's schema;
   no identifier is ever taken
   from caller input or from the
   database under audit, and
   nothing read back is executed.
   Only the stored NULL is
   judged: a present reference of
   any shape or storage class
   belongs to the orphan and FK
   verdicts, never to this one,
   and messages.reply_to is not
   read at all (NULL there is
   the legacy opener spelling
   db-13 pins healthy). */

/* 1 when an object named table
   exists with *is_table set, 0
   when absent, ESQLITE on query
   failure. A view can report a
   reference column just like a
   table, so existence alone
   cannot tell them apart. */
static int find_object(sqlite3 *db,
                       const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM"
            " sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_NULL_REFERENCE_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1,
                      SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found) {
        const unsigned char *type =
            sqlite3_column_text(st, 0);
        *is_table = type
            && strcmp((const char *)type,
                      "table") == 0;
    }
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_NULL_REFERENCE_GUARD_ESQLITE;
    return found;
}

/* 1 when the fixed count query
   reads zero rows storing the
   reference NULL, 0 when it
   reads any or the table carries
   no readable reference column
   (a table that cannot be proven
   parented reads WRONG, never
   clean on no evidence), ESQLITE
   when the count itself cannot
   run to a row. */
static int null_reference_ok(
        sqlite3 *db, const char *count_sql) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, count_sql,
                           -1, &st, NULL)
            != SQLITE_OK)
        return 0;
    int rc = sqlite3_step(st);
    long long nulls = -1;
    if (rc == SQLITE_ROW)
        nulls = sqlite3_column_int64(st, 0);
    sqlite3_finalize(st);
    if (rc != SQLITE_ROW)
        return TC_DB_NULL_REFERENCE_GUARD_ESQLITE;
    return nulls == 0;
}

static int check_one(sqlite3 *db,
                     const char *table,
                     const char *count_sql,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table,
                            &is_table);
    if (found
            == TC_DB_NULL_REFERENCE_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_NULL_REFERENCE_MISSING;
        return TC_DB_NULL_REFERENCE_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_NULL_REFERENCE_WRONG;
        return TC_DB_NULL_REFERENCE_GUARD_OK;
    }
    int clean = null_reference_ok(db,
                                  count_sql);
    if (clean
            == TC_DB_NULL_REFERENCE_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_NULL_REFERENCE_CLEAN
        : TC_DB_NULL_REFERENCE_WRONG;
    return TC_DB_NULL_REFERENCE_GUARD_OK;
}

int tc_db_null_reference_guard_check(
        sqlite3 *db,
        tc_db_null_reference_guard *out) {
    if (!db || !out)
        return TC_DB_NULL_REFERENCE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *count_sql;
        size_t field_offset;
    } checks[] = {
        { "members",
          "SELECT COUNT(*) FROM members"
          " WHERE room_id IS NULL",
          offsetof(tc_db_null_reference_guard,
                   members_room) },
        { "members",
          "SELECT COUNT(*) FROM members"
          " WHERE agent_id IS NULL",
          offsetof(tc_db_null_reference_guard,
                   members_agent) },
        { "tasks",
          "SELECT COUNT(*) FROM tasks"
          " WHERE room_id IS NULL",
          offsetof(tc_db_null_reference_guard,
                   tasks_room) },
        { "tasks",
          "SELECT COUNT(*) FROM tasks"
          " WHERE agent_id IS NULL",
          offsetof(tc_db_null_reference_guard,
                   tasks_agent) },
        { "messages",
          "SELECT COUNT(*) FROM messages"
          " WHERE room_id IS NULL",
          offsetof(tc_db_null_reference_guard,
                   messages_room) },
        { "messages",
          "SELECT COUNT(*) FROM messages"
          " WHERE agent_id IS NULL",
          offsetof(tc_db_null_reference_guard,
                   messages_agent) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0];
         i++) {
        int *field = (int *)((char *)out
            + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].count_sql,
                      field)
                != TC_DB_NULL_REFERENCE_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_NULL_REFERENCE_GUARD_ESQLITE;
        }
    }
    return TC_DB_NULL_REFERENCE_GUARD_OK;
}

long tc_db_null_reference_guard_problems(
        const tc_db_null_reference_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->members_room
            != TC_DB_NULL_REFERENCE_CLEAN) n++;
    if (guard->members_agent
            != TC_DB_NULL_REFERENCE_CLEAN) n++;
    if (guard->tasks_room
            != TC_DB_NULL_REFERENCE_CLEAN) n++;
    if (guard->tasks_agent
            != TC_DB_NULL_REFERENCE_CLEAN) n++;
    if (guard->messages_room
            != TC_DB_NULL_REFERENCE_CLEAN) n++;
    if (guard->messages_agent
            != TC_DB_NULL_REFERENCE_CLEAN) n++;
    return n;
}
