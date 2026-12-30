/* db created-parent guard module
   (db-57): see
   created_parent_guard_db57.h. */
#include "created_parent_guard_db57.h"
#include <stddef.h>
#include <string.h>

/* All table names and select
   queries below are fixed
   literals from db.c's schema; no
   identifier is ever taken from
   caller input or from the
   database under audit, and
   nothing read back is executed.
   Values are judged by byte
   length, never by C string
   length, so no trailing byte
   can hide behind a NUL. */

/* 1 when an object named table
   exists with *is_table set, 0
   when absent, ESQLITE on query
   failure. A view can report id
   and created columns just like
   a table, so existence alone
   cannot tell them apart. */
static int find_object(sqlite3 *db,
                       const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM"
            " sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_CREATED_PARENT_GUARD_ESQLITE;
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
        return TC_DB_CREATED_PARENT_GUARD_ESQLITE;
    return found;
}

/* 1 when one present text value is
   in the exact stored stamp shape
   "YYYY-MM-DD HH:MM:SS" (digits
   and separators only; whether
   the date is calendar-real is
   db-53's verdict). Both sides of
   the parent comparison share the
   fixed-width shape, so byte
   order is time order. A child
   stamp equal to its parent's is
   the default's own same-second
   output and stays clean; a
   malformed value is not judged
   here at all. */
static int value_shaped(
        const unsigned char *text,
        int bytes) {
    if (bytes != 19)
        return 0;
    if (text[4] != '-' || text[7] != '-'
            || text[10] != ' '
            || text[13] != ':'
            || text[16] != ':')
        return 0;
    for (int i = 0; i < 19; i++) {
        if (i == 4 || i == 7 || i == 10
                || i == 13 || i == 16)
            continue;
        if (text[i] < '0' || text[i] > '9')
            return 0;
    }
    return 1;
}

/* 1 when no joined child/parent
   pair the fixed select reads
   has a shape-valid child stamp
   strictly before its parent's,
   0 when one does or the tables
   carry no readable reference,
   id or created columns (a pair
   that cannot be proven ordered
   reads WRONG, never clean on no
   evidence), ESQLITE when the
   scan itself cannot run. NULL
   and non-text storage on either
   side are skipped: they are the
   notnull/default and db-48
   verdicts, not this one's. A
   child whose parent row is
   absent never joins, so it is
   the orphan/FK verdict alone. */
static int created_parent_ok(
        sqlite3 *db, const char *select_sql) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, select_sql,
                           -1, &st, NULL)
            != SQLITE_OK)
        return 0;
    int rc;
    int clean = 1;
    while (clean
           && (rc = sqlite3_step(st))
                  == SQLITE_ROW) {
        if (sqlite3_column_type(st, 0)
                != SQLITE_TEXT
            || sqlite3_column_type(st, 1)
                != SQLITE_TEXT)
            continue;
        const unsigned char *child =
            sqlite3_column_text(st, 0);
        const unsigned char *parent =
            sqlite3_column_text(st, 1);
        int child_bytes =
            sqlite3_column_bytes(st, 0);
        int parent_bytes =
            sqlite3_column_bytes(st, 1);
        if (!child || !parent
                || child_bytes < 0
                || parent_bytes < 0) {
            clean = 0;
            break;
        }
        if (!value_shaped(child, child_bytes)
            || !value_shaped(parent,
                             parent_bytes))
            continue;
        if (memcmp(child, parent, 19) < 0) {
            clean = 0;
            break;
        }
    }
    sqlite3_finalize(st);
    if (clean && rc != SQLITE_DONE)
        return TC_DB_CREATED_PARENT_GUARD_ESQLITE;
    return clean;
}

static int check_one(sqlite3 *db,
                     const char *child,
                     const char *parent,
                     const char *select_sql,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, child,
                            &is_table);
    if (found
            == TC_DB_CREATED_PARENT_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_CREATED_PARENT_MISSING;
        return TC_DB_CREATED_PARENT_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_CREATED_PARENT_WRONG;
        return TC_DB_CREATED_PARENT_GUARD_OK;
    }
    found = find_object(db, parent,
                        &is_table);
    if (found
            == TC_DB_CREATED_PARENT_GUARD_ESQLITE)
        return found;
    if (!found || !is_table) {
        *verdict = TC_DB_CREATED_PARENT_WRONG;
        return TC_DB_CREATED_PARENT_GUARD_OK;
    }
    int clean = created_parent_ok(db,
                                  select_sql);
    if (clean
            == TC_DB_CREATED_PARENT_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_CREATED_PARENT_CLEAN
        : TC_DB_CREATED_PARENT_WRONG;
    return TC_DB_CREATED_PARENT_GUARD_OK;
}

int tc_db_created_parent_guard_check(
        sqlite3 *db,
        tc_db_created_parent_guard *out) {
    if (!db || !out)
        return TC_DB_CREATED_PARENT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *child;
        const char *parent;
        const char *select_sql;
        size_t field_offset;
    } checks[] = {
        { "tasks", "rooms",
          "SELECT c.created, p.created"
          " FROM tasks c JOIN rooms p"
          " ON p.id=c.room_id",
          offsetof(tc_db_created_parent_guard,
                   tasks_room) },
        { "tasks", "agents",
          "SELECT c.created, p.created"
          " FROM tasks c JOIN agents p"
          " ON p.id=c.agent_id",
          offsetof(tc_db_created_parent_guard,
                   tasks_agent) },
        { "messages", "rooms",
          "SELECT c.created, p.created"
          " FROM messages c JOIN rooms p"
          " ON p.id=c.room_id",
          offsetof(tc_db_created_parent_guard,
                   messages_room) },
        { "messages", "agents",
          "SELECT c.created, p.created"
          " FROM messages c JOIN agents p"
          " ON p.id=c.agent_id",
          offsetof(tc_db_created_parent_guard,
                   messages_agent) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0];
         i++) {
        int *field = (int *)((char *)out
            + checks[i].field_offset);
        if (check_one(db, checks[i].child,
                      checks[i].parent,
                      checks[i].select_sql,
                      field)
                != TC_DB_CREATED_PARENT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_CREATED_PARENT_GUARD_ESQLITE;
        }
    }
    return TC_DB_CREATED_PARENT_GUARD_OK;
}

long tc_db_created_parent_guard_problems(
        const tc_db_created_parent_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->tasks_room
            != TC_DB_CREATED_PARENT_CLEAN) n++;
    if (guard->tasks_agent
            != TC_DB_CREATED_PARENT_CLEAN) n++;
    if (guard->messages_room
            != TC_DB_CREATED_PARENT_CLEAN) n++;
    if (guard->messages_agent
            != TC_DB_CREATED_PARENT_CLEAN) n++;
    return n;
}
