/* db unique guard module (db-03): see unique_guard.h. */
#include "unique_guard.h"
#include <stddef.h>
#include <string.h>

/* All table/column names below are fixed literals from db.c's
   schema; the only identifier taken from the database itself is
   an autoindex name read back from PRAGMA index_list, and it is
   length-checked and quote-escaped before reuse in a PRAGMA
   (PRAGMA does not accept bound parameters for identifiers). */

static int text_is(const unsigned char *text, const char *want) {
    return text && strcmp((const char *)text, want) == 0;
}

/* Build "PRAGMA <pragma>(<ident>)" into sql. Identifiers from
   the schema are plain, but an autoindex name comes from the
   file under audit, so a double quote in it is doubled rather
   than trusted. Returns 0, or ESQLITE when it cannot fit. */
static int pragma_sql(char *sql, size_t cap, const char *pragma,
                      const char *ident) {
    size_t n = strlen(pragma);
    size_t m = strlen(ident);
    if (n + 2 * m + 16 >= cap) return TC_DB_UNIQUE_GUARD_ESQLITE;
    char *p = sql;
    memcpy(p, "PRAGMA ", 7); p += 7;
    memcpy(p, pragma, n); p += n;
    *p++ = '(';
    *p++ = '"';
    for (size_t i = 0; i < m; i++) {
        if (ident[i] == '"') *p++ = '"';
        *p++ = ident[i];
    }
    *p++ = '"';
    *p++ = ')';
    *p = '\0';
    return 0;
}

/* 1 when an object named table exists with *is_table set,
   0 when absent, ESQLITE on query failure. A view carries no
   constraints, so existence alone cannot tell it apart from a
   table missing its UNIQUE. */
static int find_object(sqlite3 *db, const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_UNIQUE_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found)
        *is_table = text_is(sqlite3_column_text(st, 0), "table");
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_UNIQUE_GUARD_ESQLITE;
    return found;
}

/* 1 when table declares a NOT NULL column named name,
   0 when it does not, ESQLITE on query failure.
   PRAGMA table_info columns: cid, name, type, notnull,
   dflt_value, pk. */
static int name_not_null(sqlite3 *db, const char *table) {
    char sql[128];
    if (pragma_sql(sql, sizeof sql, "table_info", table))
        return TC_DB_UNIQUE_GUARD_ESQLITE;
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_UNIQUE_GUARD_ESQLITE;
    int verdict = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (text_is(sqlite3_column_text(st, 1), "name"))
            verdict = sqlite3_column_int(st, 3) == 1;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_UNIQUE_GUARD_ESQLITE;
    return verdict;
}

/* 1 when the named index is a unique key on exactly the one
   column name, ascending, BINARY collation; 0 otherwise,
   ESQLITE on query failure. PRAGMA index_xinfo columns:
   seqno, cid, name, desc, coll, key. Non-key rows (the rowid
   tail SQLite appends) are ignored; a composite, descending
   or NOCASE key is not the identity db.c declares. */
static int index_is_name_key(sqlite3 *db, const char *index_name) {
    char sql[256];
    if (pragma_sql(sql, sizeof sql, "index_xinfo", index_name))
        return TC_DB_UNIQUE_GUARD_ESQLITE;
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_UNIQUE_GUARD_ESQLITE;
    int keys = 0;
    int match = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (sqlite3_column_int(st, 5) != 1) continue;
        keys++;
        if (text_is(sqlite3_column_text(st, 2), "name")
                && sqlite3_column_int(st, 3) == 0
                && text_is(sqlite3_column_text(st, 4), "BINARY"))
            match++;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_UNIQUE_GUARD_ESQLITE;
    return keys == 1 && match == 1;
}

/* 1 when table carries exactly one column-declared UNIQUE
   constraint and it is the name key, 0 when it carries
   anything else, ESQLITE on query failure.
   PRAGMA index_list columns: seq, name, unique, origin,
   partial. Origin 'u' marks a UNIQUE constraint, 'c' a
   CREATE INDEX, 'pk' a primary key; only 'u' counts, and a
   second 'u' (say UNIQUE on role beside name) is an extra
   constraint db.c never declared, so it reads not-exact. */
static int unique_matches(sqlite3 *db, const char *table) {
    char sql[128];
    if (pragma_sql(sql, sizeof sql, "index_list", table))
        return TC_DB_UNIQUE_GUARD_ESQLITE;
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL) != SQLITE_OK)
        return TC_DB_UNIQUE_GUARD_ESQLITE;
    char only[128];
    only[0] = '\0';
    int declared = 0;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (!text_is(sqlite3_column_text(st, 3), "u")) continue;
        declared++;
        const unsigned char *name = sqlite3_column_text(st, 1);
        if (sqlite3_column_int(st, 2) != 1
                || sqlite3_column_int(st, 4) != 0
                || !name || strlen((const char *)name) >= sizeof only)
            declared += 100;  /* malformed: cannot read exact */
        else
            memcpy(only, name, strlen((const char *)name) + 1);
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE) return TC_DB_UNIQUE_GUARD_ESQLITE;
    if (declared != 1) return 0;
    return index_is_name_key(db, only);
}

static int check_one(sqlite3 *db, const char *table,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table, &is_table);
    if (found == TC_DB_UNIQUE_GUARD_ESQLITE) return found;
    if (!found) {
        *verdict = TC_DB_UNIQUE_MISSING;
        return TC_DB_UNIQUE_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_UNIQUE_WRONG;
        return TC_DB_UNIQUE_GUARD_OK;
    }
    int not_null = name_not_null(db, table);
    if (not_null == TC_DB_UNIQUE_GUARD_ESQLITE) return not_null;
    int unique = unique_matches(db, table);
    if (unique == TC_DB_UNIQUE_GUARD_ESQLITE) return unique;
    *verdict = (not_null && unique)
        ? TC_DB_UNIQUE_PRESENT : TC_DB_UNIQUE_WRONG;
    return TC_DB_UNIQUE_GUARD_OK;
}

int tc_db_unique_guard_check(sqlite3 *db, tc_db_unique_guard *out) {
    if (!db || !out) return TC_DB_UNIQUE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        size_t field_offset;
    } checks[] = {
        { "agents", offsetof(tc_db_unique_guard, agents_name) },
        { "rooms", offsetof(tc_db_unique_guard, rooms_name) },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        int *field = (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, field)
                != TC_DB_UNIQUE_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_UNIQUE_GUARD_ESQLITE;
        }
    }
    return TC_DB_UNIQUE_GUARD_OK;
}

long tc_db_unique_guard_problems(const tc_db_unique_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents_name != TC_DB_UNIQUE_PRESENT) n++;
    if (guard->rooms_name != TC_DB_UNIQUE_PRESENT) n++;
    return n;
}
