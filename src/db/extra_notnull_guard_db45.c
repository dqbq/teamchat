/* db extra-notnull guard module
   (db-45): see
   extra_notnull_guard_db45.h. */
#include "extra_notnull_guard_db45.h"
#include <stddef.h>
#include <string.h>

/* All table/column names below are
   fixed literals from db.c's schema;
   no identifier is ever taken from
   caller input, so the PRAGMA
   strings need no quoting or
   binding (PRAGMA does not accept
   bound parameters for identifiers
   anyway). The stored CREATE TABLE
   text is only read, to leave a
   WITHOUT ROWID table to db-29. */

static int lower_of(unsigned char c) {
    return (c >= 'A' && c <= 'Z')
        ? c - 'A' + 'a' : c;
}

static int ident_start(unsigned char c) {
    return (c >= 'A' && c <= 'Z')
        || (c >= 'a' && c <= 'z')
        || c == '_' || c >= 128;
}

static int ident_char(unsigned char c) {
    return ident_start(c)
        || (c >= '0' && c <= '9')
        || c == '$';
}

static int word_is(const char *sql, size_t start,
                   size_t len, const char *word) {
    size_t k = 0;
    while (word[k] && k < len
           && lower_of((unsigned char)
                       sql[start + k])
                  == word[k])
        k++;
    return word[k] == '\0' && k == len;
}

/* 1 when the stored CREATE TABLE
   text carries WITHOUT ROWID as
   consecutive whole words separated
   only by whitespace, any case.
   SQLite then implicitly marks the
   primary-key columns NOT NULL, so
   their notnull flag is db-29's
   fault, not an extra declaration
   this guard may double-count. */
static int has_without_rowid(const char *sql) {
    size_t i = 0;
    int prev_without = 0;
    while (sql[i]) {
        unsigned char c =
            (unsigned char)sql[i];
        if (ident_start(c)) {
            size_t start = i;
            while (ident_char(
                       (unsigned char)sql[i]))
                i++;
            if (prev_without
                && word_is(sql, start,
                           i - start, "rowid"))
                return 1;
            prev_without = word_is(
                sql, start, i - start,
                "without");
        } else {
            if (c != ' ' && c != '\t'
                && c != '\n' && c != '\r'
                && c != '\f' && c != '\v')
                prev_without = 0;
            i++;
        }
    }
    return 0;
}

/* 1 when an object named table
   exists with *is_table and
   *without_rowid set, 0 when
   absent, ESQLITE on query failure.
   A view reports its columns
   through table_info just like a
   table, so existence alone cannot
   tell them apart. */
static int find_object(sqlite3 *db,
                       const char *table,
                       int *is_table,
                       int *without_rowid) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type, sql FROM"
            " sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1,
                      SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found) {
        const unsigned char *type =
            sqlite3_column_text(st, 0);
        const unsigned char *sql =
            sqlite3_column_text(st, 1);
        *is_table = type
            && strcmp((const char *)type,
                      "table") == 0;
        *without_rowid = sql
            && has_without_rowid(
                   (const char *)sql);
    }
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE;
    return found;
}

/* 1 when every expected-nullable
   column cols[0..ncols) of table is
   present in table_info with
   notnull=0. PRAGMA table_info
   columns: cid, name, type, notnull,
   dflt, pk. Columns outside the
   expected set (the declared NOT
   NULL six, any extra column) are
   other guards' verdicts and are
   not re-judged here. */
static int nullable_match(
        sqlite3 *db, const char *table,
        const char *const *cols,
        size_t ncols) {
    char sql[96];
    size_t n = strlen(table);
    if (n + 24 >= sizeof sql)
        return TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA table_info(", 18);
    memcpy(sql + 18, table, n);
    memcpy(sql + 18 + n, ")", 2);
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1,
                           &st, NULL)
            != SQLITE_OK)
        return TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE;
    size_t found = 0;
    int match = 1;
    int rc;
    while ((rc = sqlite3_step(st))
               == SQLITE_ROW) {
        const unsigned char *name =
            sqlite3_column_text(st, 1);
        if (!name) continue;
        for (size_t i = 0; i < ncols; i++) {
            if (strcmp((const char *)name,
                       cols[i]) != 0)
                continue;
            found++;
            if (sqlite3_column_int(st, 3)
                    != 0)
                match = 0;
        }
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE)
        return TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE;
    return match && found == ncols;
}

static int check_one(
        sqlite3 *db, const char *table,
        const char *const *cols,
        size_t ncols, int *verdict) {
    int is_table = 0, without_rowid = 0;
    int found = find_object(db, table,
                            &is_table,
                            &without_rowid);
    if (found
            == TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_EXTRA_NOTNULL_MISSING;
        return TC_DB_EXTRA_NOTNULL_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_EXTRA_NOTNULL_WRONG;
        return TC_DB_EXTRA_NOTNULL_GUARD_OK;
    }
    if (without_rowid) {
        *verdict = TC_DB_EXTRA_NOTNULL_CLEAN;
        return TC_DB_EXTRA_NOTNULL_GUARD_OK;
    }
    int match = nullable_match(db, table,
                               cols, ncols);
    if (match
            == TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE)
        return match;
    *verdict = match
        ? TC_DB_EXTRA_NOTNULL_CLEAN
        : TC_DB_EXTRA_NOTNULL_WRONG;
    return TC_DB_EXTRA_NOTNULL_GUARD_OK;
}

int tc_db_extra_notnull_guard_check(
        sqlite3 *db,
        tc_db_extra_notnull_guard *out) {
    if (!db || !out)
        return TC_DB_EXTRA_NOTNULL_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const char *const agents_cols[] = {
        "id", "created",
    };
    static const char *const rooms_cols[] = {
        "id", "created",
    };
    static const char *const members_cols[] = {
        "room_id", "agent_id",
    };
    static const char *const tasks_cols[] = {
        "id", "room_id", "agent_id",
        "status", "created",
    };
    static const char *const messages_cols[] = {
        "id", "room_id", "agent_id",
        "created", "reply_to",
    };
    static const struct {
        const char *table;
        const char *const *cols;
        size_t ncols;
        size_t field_offset;
    } checks[] = {
        { "agents", agents_cols, 2,
          offsetof(tc_db_extra_notnull_guard,
                   agents) },
        { "rooms", rooms_cols, 2,
          offsetof(tc_db_extra_notnull_guard,
                   rooms) },
        { "members", members_cols, 2,
          offsetof(tc_db_extra_notnull_guard,
                   members) },
        { "tasks", tasks_cols, 5,
          offsetof(tc_db_extra_notnull_guard,
                   tasks) },
        { "messages", messages_cols, 5,
          offsetof(tc_db_extra_notnull_guard,
                   messages) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0];
         i++) {
        int *field = (int *)((char *)out
            + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].cols,
                      checks[i].ncols, field)
                != TC_DB_EXTRA_NOTNULL_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_EXTRA_NOTNULL_GUARD_ESQLITE;
        }
    }
    return TC_DB_EXTRA_NOTNULL_GUARD_OK;
}

long tc_db_extra_notnull_guard_problems(
        const tc_db_extra_notnull_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_EXTRA_NOTNULL_CLEAN) n++;
    if (guard->rooms
            != TC_DB_EXTRA_NOTNULL_CLEAN) n++;
    if (guard->members
            != TC_DB_EXTRA_NOTNULL_CLEAN) n++;
    if (guard->tasks
            != TC_DB_EXTRA_NOTNULL_CLEAN) n++;
    if (guard->messages
            != TC_DB_EXTRA_NOTNULL_CLEAN) n++;
    return n;
}
