/* db conflict guard module (db-24): see
   conflict_guard.h. */
#include "conflict_guard.h"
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

/* 1 when sql[start..start+len) spells word, any
   case. The caller has already established word
   boundaries on both sides, so on_conflict and
   conflicts never match. */
static int word_is(const char *sql, size_t start,
                   size_t len, const char *word) {
    if (len != strlen(word)) return 0;
    for (size_t k = 0; k < len; k++)
        if (lower_of((unsigned char)sql[start + k])
                != word[k])
            return 0;
    return 1;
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

/* 1 when the stored CREATE TABLE text carries an
   ON CONFLICT clause: the two keywords as adjacent
   word tokens, any case, with only whitespace or
   comments between them (both are legal there).
   Either word alone, the pair inside a literal,
   quoted identifier or comment, or a longer
   identifier such as on_conflict is not a clause.
   Any other token between the words breaks the
   pair, as it would break the clause itself. */
static int has_conflict_clause(const char *sql) {
    size_t i = 0;
    int prev_on = 0;
    while (sql[i]) {
        unsigned char c = (unsigned char)sql[i];
        if (c == '\'' || c == '"' || c == '`') {
            i = skip_quoted(sql, i);
            prev_on = 0;
        } else if (c == '[') {
            while (sql[i] && sql[i] != ']') i++;
            if (sql[i]) i++;
            prev_on = 0;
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
            if (prev_on
                    && word_is(sql, start, i - start,
                               "conflict"))
                return 1;
            prev_on = word_is(sql, start, i - start, "on");
        } else if (c >= '0' && c <= '9') {
            /* A number token: consume it whole so a
               digit run can never expose a word
               behind it. */
            while (ident_char((unsigned char)sql[i])
                   || sql[i] == '.')
                i++;
            prev_on = 0;
        } else {
            if (c != ' ' && c != '\t' && c != '\n'
                    && c != '\r' && c != '\f'
                    && c != '\v')
                prev_on = 0;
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
        return TC_DB_CONFLICT_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    if (rc == SQLITE_ROW) {
        const unsigned char *type =
            sqlite3_column_text(st, 0);
        const unsigned char *sql =
            sqlite3_column_text(st, 1);
        /* A view is not the intended table, and a
           table whose declaration cannot be read
           cannot be proven clause-free: both read
           WRONG, never a clean verdict on no
           evidence. */
        *verdict = (type && sql
                    && strcmp((const char *)type,
                              "table") == 0
                    && !has_conflict_clause(
                           (const char *)sql))
            ? TC_DB_CONFLICT_CLEAN : TC_DB_CONFLICT_WRONG;
    } else if (rc == SQLITE_DONE) {
        *verdict = TC_DB_CONFLICT_MISSING;
    } else {
        sqlite3_finalize(st);
        return TC_DB_CONFLICT_GUARD_ESQLITE;
    }
    sqlite3_finalize(st);
    return TC_DB_CONFLICT_GUARD_OK;
}

int tc_db_conflict_guard_check(sqlite3 *db,
                               tc_db_conflict_guard *out) {
    if (!db || !out) return TC_DB_CONFLICT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        size_t field_offset;
    } checks[] = {
        { "agents", offsetof(tc_db_conflict_guard, agents) },
        { "rooms", offsetof(tc_db_conflict_guard, rooms) },
        { "members",
          offsetof(tc_db_conflict_guard, members) },
        { "tasks", offsetof(tc_db_conflict_guard, tasks) },
        { "messages",
          offsetof(tc_db_conflict_guard, messages) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0]; i++) {
        int *field =
            (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, checks[i].table, field)
                != TC_DB_CONFLICT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_CONFLICT_GUARD_ESQLITE;
        }
    }
    return TC_DB_CONFLICT_GUARD_OK;
}

long tc_db_conflict_guard_problems(
        const tc_db_conflict_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents != TC_DB_CONFLICT_CLEAN) n++;
    if (guard->rooms != TC_DB_CONFLICT_CLEAN) n++;
    if (guard->members != TC_DB_CONFLICT_CLEAN) n++;
    if (guard->tasks != TC_DB_CONFLICT_CLEAN) n++;
    if (guard->messages != TC_DB_CONFLICT_CLEAN) n++;
    return n;
}
