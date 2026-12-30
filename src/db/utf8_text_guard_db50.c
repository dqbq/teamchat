/* db utf8-text guard module
   (db-50): see
   utf8_text_guard_db50.h. */
#include "utf8_text_guard_db50.h"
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
   length, so a stored NUL cannot
   hide the bytes behind it. */

/* 1 when an object named table
   exists with *is_table set, 0 when
   absent, ESQLITE on query failure.
   A view can report TEXT columns
   just like a table, so existence
   alone cannot tell them apart. */
static int find_object(sqlite3 *db,
                       const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM"
            " sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_UTF8_TEXT_GUARD_ESQLITE;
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
        return TC_DB_UTF8_TEXT_GUARD_ESQLITE;
    return found;
}

static int is_continuation(unsigned char c) {
    return (c & 0xC0) == 0x80;
}

/* 1 when s[0..n) is valid UTF-8
   (RFC 3629). The second byte's
   range is what refuses the
   overlong forms (E0/F0 with a low
   second byte, C0/C1 outright),
   the surrogates (ED with a high
   second byte) and anything past
   U+10FFFF (F4 with a high second
   byte, F5..FF outright); the
   length checks refuse stray
   continuations and sequences
   truncated at the value's end. */
static int valid_utf8(const unsigned char *s,
                      int n) {
    int i = 0;
    while (i < n) {
        unsigned char c = s[i];
        int len;
        unsigned char lo = 0x80, hi = 0xBF;
        if (c < 0x80) { i++; continue; }
        if (c >= 0xC2 && c <= 0xDF) len = 2;
        else if (c == 0xE0) {
            len = 3; lo = 0xA0;
        } else if (c == 0xED) {
            len = 3; hi = 0x9F;
        } else if (c >= 0xE1 && c <= 0xEF)
            len = 3;
        else if (c == 0xF0) {
            len = 4; lo = 0x90;
        } else if (c == 0xF4) {
            len = 4; hi = 0x8F;
        } else if (c >= 0xF1 && c <= 0xF3)
            len = 4;
        else return 0;
        if (i + len > n) return 0;
        if (s[i + 1] < lo || s[i + 1] > hi)
            return 0;
        for (int k = 2; k < len; k++)
            if (!is_continuation(s[i + k]))
                return 0;
        i += len;
    }
    return 1;
}

/* 1 when every present text value
   the fixed select reads is valid
   UTF-8, 0 when one is not or the
   table carries no readable TEXT
   column (a value that cannot be
   proven valid reads WRONG, never
   clean on no evidence), ESQLITE
   when the scan itself cannot
   run. NULL and non-text storage
   are skipped: they are the
   notnull/default and db-48
   verdicts, not this one's. */
static int text_valid(sqlite3 *db,
                      const char *select_sql) {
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
        int cols = sqlite3_column_count(st);
        for (int col = 0; col < cols; col++) {
            if (sqlite3_column_type(st, col)
                    != SQLITE_TEXT)
                continue;
            const unsigned char *text =
                sqlite3_column_text(st, col);
            int bytes =
                sqlite3_column_bytes(st, col);
            if (!text || bytes < 0
                    || !valid_utf8(text, bytes)) {
                clean = 0;
                break;
            }
        }
    }
    sqlite3_finalize(st);
    if (clean && rc != SQLITE_DONE)
        return TC_DB_UTF8_TEXT_GUARD_ESQLITE;
    return clean;
}

static int check_one(sqlite3 *db,
                     const char *table,
                     const char *select_sql,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table,
                            &is_table);
    if (found
            == TC_DB_UTF8_TEXT_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_UTF8_TEXT_MISSING;
        return TC_DB_UTF8_TEXT_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_UTF8_TEXT_WRONG;
        return TC_DB_UTF8_TEXT_GUARD_OK;
    }
    int clean = text_valid(db, select_sql);
    if (clean
            == TC_DB_UTF8_TEXT_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_UTF8_TEXT_CLEAN
        : TC_DB_UTF8_TEXT_WRONG;
    return TC_DB_UTF8_TEXT_GUARD_OK;
}

int tc_db_utf8_text_guard_check(
        sqlite3 *db,
        tc_db_utf8_text_guard *out) {
    if (!db || !out)
        return TC_DB_UTF8_TEXT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *select_sql;
        size_t field_offset;
    } checks[] = {
        { "agents",
          "SELECT name,role,created"
          " FROM agents",
          offsetof(tc_db_utf8_text_guard,
                   agents) },
        { "rooms",
          "SELECT name,topic,created"
          " FROM rooms",
          offsetof(tc_db_utf8_text_guard,
                   rooms) },
        { "tasks",
          "SELECT task,status,created"
          " FROM tasks",
          offsetof(tc_db_utf8_text_guard,
                   tasks) },
        { "messages",
          "SELECT body,created"
          " FROM messages",
          offsetof(tc_db_utf8_text_guard,
                   messages) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0];
         i++) {
        int *field = (int *)((char *)out
            + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].select_sql,
                      field)
                != TC_DB_UTF8_TEXT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_UTF8_TEXT_GUARD_ESQLITE;
        }
    }
    return TC_DB_UTF8_TEXT_GUARD_OK;
}

long tc_db_utf8_text_guard_problems(
        const tc_db_utf8_text_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_UTF8_TEXT_CLEAN) n++;
    if (guard->rooms
            != TC_DB_UTF8_TEXT_CLEAN) n++;
    if (guard->tasks
            != TC_DB_UTF8_TEXT_CLEAN) n++;
    if (guard->messages
            != TC_DB_UTF8_TEXT_CLEAN) n++;
    return n;
}
