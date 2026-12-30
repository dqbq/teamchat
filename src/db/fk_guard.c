/* db fk guard module (db-02): see fk_guard.h. */
#include "fk_guard.h"
#include <stddef.h>
#include <string.h>

/* All table/column names below are fixed literals from db.c's
   schema; no identifier is ever taken from caller input, so the
   PRAGMA strings need no quoting or binding (PRAGMA does not
   accept bound parameters for identifiers anyway). */

static int text_is(const unsigned char *text, const char *want) {
    return text && strcmp((const char *)text, want) == 0;
}

/* 1 when an object named table exists with *is_table set,
   0 when absent, TC_DB_FK_GUARD_ESQLITE on query failure.
   A view carries no foreign keys, so existence alone cannot
   tell it apart from a table missing its references. */
static int find_object(sqlite3 *db, const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_FK_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found) {
        const unsigned char *type = sqlite3_column_text(st, 0);
        *is_table = text_is(type, "table");
    }
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_FK_GUARD_ESQLITE;
    return found;
}

/* 1 when table declares exactly the two references db.c
   writes, 0 when it declares anything else,
   TC_DB_FK_GUARD_ESQLITE on query failure.
   PRAGMA foreign_key_list columns: id, seq, table, from, to,
   on_update, on_delete, match. Declaration order (id) is not
   part of the contract, so the pair is matched as a set; a
   duplicate, a composite key (seq > 0), a CASCADE action or a
   third reference all read as not-exact. */
static int references_match(sqlite3 *db, const char *table) {
    char sql[96];
    size_t n = strlen(table);
    if (n + 28 >= sizeof sql) return TC_DB_FK_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA foreign_key_list(", 24);
    memcpy(sql + 24, table, n);
    memcpy(sql + 24 + n, ")", 2);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_FK_GUARD_ESQLITE;
    int seen_room = 0;
    int seen_agent = 0;
    int rows = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        rows++;
        int seq = sqlite3_column_int(st, 1);
        const unsigned char *parent = sqlite3_column_text(st, 2);
        const unsigned char *from = sqlite3_column_text(st, 3);
        const unsigned char *to = sqlite3_column_text(st, 4);
        const unsigned char *on_update =
            sqlite3_column_text(st, 5);
        const unsigned char *on_delete =
            sqlite3_column_text(st, 6);
        const unsigned char *match = sqlite3_column_text(st, 7);
        if (seq != 0 || !text_is(to, "id")
                || !text_is(on_update, "NO ACTION")
                || !text_is(on_delete, "NO ACTION")
                || !text_is(match, "NONE"))
            continue;
        if (text_is(parent, "rooms") && text_is(from, "room_id"))
            seen_room++;
        else if (text_is(parent, "agents")
                && text_is(from, "agent_id"))
            seen_agent++;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_FK_GUARD_ESQLITE;
    return rows == 2 && seen_room == 1 && seen_agent == 1;
}

static int check_one(sqlite3 *db, const char *table,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table, &is_table);
    if (found == TC_DB_FK_GUARD_ESQLITE) return found;
    if (!found) {
        *verdict = TC_DB_FK_MISSING;
        return TC_DB_FK_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_FK_WRONG;
        return TC_DB_FK_GUARD_OK;
    }
    int match = references_match(db, table);
    if (match == TC_DB_FK_GUARD_ESQLITE) return match;
    *verdict = match ? TC_DB_FK_PRESENT : TC_DB_FK_WRONG;
    return TC_DB_FK_GUARD_OK;
}

int tc_db_fk_guard_check(sqlite3 *db, tc_db_fk_guard *out) {
    if (!db || !out) return TC_DB_FK_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        size_t field_offset;
    } checks[] = {
        { "members", offsetof(tc_db_fk_guard, members) },
        { "tasks", offsetof(tc_db_fk_guard, tasks) },
        { "messages", offsetof(tc_db_fk_guard, messages) },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        int *field = (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, field)
                != TC_DB_FK_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_FK_GUARD_ESQLITE;
        }
    }
    return TC_DB_FK_GUARD_OK;
}

long tc_db_fk_guard_problems(const tc_db_fk_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->members != TC_DB_FK_PRESENT) n++;
    if (guard->tasks != TC_DB_FK_PRESENT) n++;
    if (guard->messages != TC_DB_FK_PRESENT) n++;
    return n;
}
