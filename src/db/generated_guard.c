/* db generated guard module (db-23): see
   generated_guard.h. */
#include "generated_guard.h"
#include <stddef.h>
#include <string.h>

/* All table names below are fixed literals from db.c's
   schema; no identifier is ever taken from caller input
   or from the database under audit, so the PRAGMA
   strings need no quoting or binding (PRAGMA does not
   accept bound parameters for identifiers anyway). The
   existence probe binds the same literal. */

/* 1 when an object named table exists with *is_table
   set, 0 when absent, TC_DB_GENERATED_GUARD_ESQLITE on
   query failure. Names match case-insensitively, as
   SQLite resolves them. A view reports columns through
   table_xinfo just like a table, so existence alone
   cannot tell them apart. */
static int find_object(sqlite3 *db, const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM sqlite_master"
            " WHERE name=?1 COLLATE NOCASE",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_GENERATED_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found) {
        const unsigned char *type =
            sqlite3_column_text(st, 0);
        *is_table = type
            && strcmp((const char *)type, "table") == 0;
    }
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_GENERATED_GUARD_ESQLITE;
    return found;
}

/* 1 when table carries any hidden column, 0 when every
   column is ordinary, TC_DB_GENERATED_GUARD_ESQLITE on
   query failure. PRAGMA table_xinfo columns: cid, name,
   type, notnull, dflt, pk, hidden -- hidden is 2 for a
   VIRTUAL generated column, 3 for STORED, 1 for a
   virtual table's hidden column, 0 otherwise. Any
   nonzero value is a column db.c never declared and
   table_info never showed, so all of them read WRONG;
   ordinary extra columns (hidden 0) are left to the
   table guard's exact-column verdict. */
static int has_hidden(sqlite3 *db, const char *table) {
    char sql[96];
    size_t n = strlen(table);
    if (n + 25 >= sizeof sql)
        return TC_DB_GENERATED_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA table_xinfo(", 19);
    memcpy(sql + 19, table, n);
    memcpy(sql + 19 + n, ")", 2);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL)
            != SQLITE_OK)
        return TC_DB_GENERATED_GUARD_ESQLITE;
    int hidden = 0;
    int seen = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        seen++;
        if (sqlite3_column_int(st, 6) != 0) hidden = 1;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE || seen == 0)
        return TC_DB_GENERATED_GUARD_ESQLITE;
    return hidden;
}

static int check_one(sqlite3 *db, const char *table,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table, &is_table);
    if (found == TC_DB_GENERATED_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_GENERATED_MISSING;
        return TC_DB_GENERATED_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_GENERATED_WRONG;
        return TC_DB_GENERATED_GUARD_OK;
    }
    int hidden = has_hidden(db, table);
    if (hidden == TC_DB_GENERATED_GUARD_ESQLITE)
        return hidden;
    *verdict = hidden ? TC_DB_GENERATED_WRONG
                      : TC_DB_GENERATED_CLEAN;
    return TC_DB_GENERATED_GUARD_OK;
}

int tc_db_generated_guard_check(sqlite3 *db,
                                tc_db_generated_guard *out) {
    if (!db || !out) return TC_DB_GENERATED_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        size_t field_offset;
    } checks[] = {
        { "agents",
          offsetof(tc_db_generated_guard, agents) },
        { "rooms",
          offsetof(tc_db_generated_guard, rooms) },
        { "members",
          offsetof(tc_db_generated_guard, members) },
        { "tasks",
          offsetof(tc_db_generated_guard, tasks) },
        { "messages",
          offsetof(tc_db_generated_guard, messages) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0]; i++) {
        int *field =
            (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, field)
                != TC_DB_GENERATED_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_GENERATED_GUARD_ESQLITE;
        }
    }
    return TC_DB_GENERATED_GUARD_OK;
}

long tc_db_generated_guard_problems(
        const tc_db_generated_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents != TC_DB_GENERATED_CLEAN) n++;
    if (guard->rooms != TC_DB_GENERATED_CLEAN) n++;
    if (guard->members != TC_DB_GENERATED_CLEAN) n++;
    if (guard->tasks != TC_DB_GENERATED_CLEAN) n++;
    if (guard->messages != TC_DB_GENERATED_CLEAN) n++;
    return n;
}
