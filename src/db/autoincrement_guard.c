/* db autoincrement guard module (db-25): see
   autoincrement_guard.h. */
#include "autoincrement_guard.h"
#include <stddef.h>
#include <string.h>

/* All table names below are fixed literals from
   db.c's schema and are bound as parameters, never
   interpolated: nothing here is taken from the
   database under audit except the stored CREATE
   TABLE text being scanned, and that text is only
   read, never executed. */

static int ident_start(unsigned char c) {
    return (c >= 'A' && c <= 'Z')
        || (c >= 'a' && c <= 'z')
        || c == '_' || c >= 128;
}

static int ident_char(unsigned char c) {
    return ident_start(c) || (c >= '0' && c <= '9')
        || c == '$';
}

static int lower_of(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ? c - 'A' + 'a' : c;
}

/* Skip a quoted run starting at sql[i] (a string
   literal or quoted identifier), honouring the
   doubled-quote escape SQLite uses for ', " and `.
   Returns the index just past the closing quote,
   or the end of the text when the run never
   closes. */
static size_t skip_quoted(const char *sql, size_t i) {
    char quote = sql[i++];
    while (sql[i]) {
        if (sql[i] == quote) {
            if (sql[i + 1] == quote) { i += 2; continue; }
            return i + 1;
        }
        i++;
    }
    return i;
}

/* 1 when the stored CREATE TABLE text carries the
   AUTOINCREMENT keyword as a whole word token, any
   case, outside literals, quoted identifiers and
   comments. A longer identifier such as
   autoincrement_flag is not the keyword: the caller
   tokenises whole identifiers, so both boundaries
   are already established. */
static int has_autoincrement(const char *sql) {
    static const char word[] = "autoincrement";
    size_t i = 0;
    while (sql[i]) {
        unsigned char c = (unsigned char)sql[i];
        if (c == '\'' || c == '"' || c == '`') {
            i = skip_quoted(sql, i);
        } else if (c == '[') {
            while (sql[i] && sql[i] != ']') i++;
            if (sql[i]) i++;
        } else if (c == '-' && sql[i + 1] == '-') {
            while (sql[i] && sql[i] != '\n') i++;
        } else if (c == '/' && sql[i + 1] == '*') {
            i += 2;
            while (sql[i] && !(sql[i] == '*'
                               && sql[i + 1] == '/'))
                i++;
            if (sql[i]) i += 2;
        } else if (ident_start(c)) {
            size_t start = i;
            while (ident_char((unsigned char)sql[i])) i++;
            if (i - start == sizeof word - 1) {
                size_t k = 0;
                while (k < sizeof word - 1
                       && lower_of(
                              (unsigned char)sql[start + k])
                              == word[k])
                    k++;
                if (k == sizeof word - 1) return 1;
            }
        } else if (c >= '0' && c <= '9') {
            /* A number token: consume it whole so a
               digit run can never expose a word
               behind it. */
            while (ident_char((unsigned char)sql[i])
                   || sql[i] == '.')
                i++;
        } else {
            i++;
        }
    }
    return 0;
}

static int check_one(sqlite3 *db, const char *table,
                     int *verdict) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type, sql FROM sqlite_master"
            " WHERE name=?1 COLLATE NOCASE",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_AUTOINCREMENT_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        const unsigned char *type =
            sqlite3_column_text(st, 0);
        const unsigned char *sql =
            sqlite3_column_text(st, 1);
        /* A view is not the intended table, and a
           table whose declaration cannot be read
           cannot be proven keyword-free: both read
           WRONG, never a clean verdict on no
           evidence. */
        *verdict = (type && sql
                    && strcmp((const char *)type,
                              "table") == 0
                    && !has_autoincrement(
                           (const char *)sql))
            ? TC_DB_AUTOINCREMENT_CLEAN
            : TC_DB_AUTOINCREMENT_WRONG;
    } else if (rc == SQLITE_DONE) {
        *verdict = TC_DB_AUTOINCREMENT_MISSING;
    } else {
        sqlite3_finalize(st);
        return TC_DB_AUTOINCREMENT_GUARD_ESQLITE;
    }
    sqlite3_finalize(st);
    return TC_DB_AUTOINCREMENT_GUARD_OK;
}

int tc_db_autoincrement_guard_check(
        sqlite3 *db, tc_db_autoincrement_guard *out) {
    if (!db || !out)
        return TC_DB_AUTOINCREMENT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        size_t field_offset;
    } checks[] = {
        { "agents",
          offsetof(tc_db_autoincrement_guard, agents) },
        { "rooms",
          offsetof(tc_db_autoincrement_guard, rooms) },
        { "members",
          offsetof(tc_db_autoincrement_guard, members) },
        { "tasks",
          offsetof(tc_db_autoincrement_guard, tasks) },
        { "messages",
          offsetof(tc_db_autoincrement_guard, messages) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0]; i++) {
        int *field =
            (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, field)
                != TC_DB_AUTOINCREMENT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_AUTOINCREMENT_GUARD_ESQLITE;
        }
    }
    return TC_DB_AUTOINCREMENT_GUARD_OK;
}

long tc_db_autoincrement_guard_problems(
        const tc_db_autoincrement_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents != TC_DB_AUTOINCREMENT_CLEAN) n++;
    if (guard->rooms != TC_DB_AUTOINCREMENT_CLEAN) n++;
    if (guard->members != TC_DB_AUTOINCREMENT_CLEAN) n++;
    if (guard->tasks != TC_DB_AUTOINCREMENT_CLEAN) n++;
    if (guard->messages != TC_DB_AUTOINCREMENT_CLEAN) n++;
    return n;
}
