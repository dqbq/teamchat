/* db created-stamp guard module
   (db-53): see
   created_stamp_guard_db53.h. */
#include "created_stamp_guard_db53.h"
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
   failure. A view can report a
   created column just like a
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
        return TC_DB_CREATED_STAMP_GUARD_ESQLITE;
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
        return TC_DB_CREATED_STAMP_GUARD_ESQLITE;
    return found;
}

static int field2(const unsigned char *s, int i) {
    return (s[i] - '0') * 10 + (s[i + 1] - '0');
}

static int is_leap(int year) {
    return (year % 4 == 0 && year % 100 != 0)
        || year % 400 == 0;
}

/* 1 when one present text value is
   a calendar-real stamp in the
   exact stored shape
   "YYYY-MM-DD HH:MM:SS": the same
   acceptance the message-time reader
   applies before emitting a wire
   time, judged here on the stored
   bytes so doctor names a stamp
   that reader would reject. A 'T'
   separator, a 'Z' suffix, a
   truncated or over-long value,
   2026-02-29 and 24:00:00 all
   fail; nothing is repaired or
   guessed. */
static int value_stamp_ok(
        const unsigned char *text,
        int bytes) {
    static const int month_days[12] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };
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
    int year = field2(text, 0) * 100
        + field2(text, 2);
    int month = field2(text, 5);
    int day = field2(text, 8);
    int hour = field2(text, 11);
    int minute = field2(text, 14);
    int second = field2(text, 17);
    if (year < 1 || month < 1 || month > 12)
        return 0;
    int max_day = month_days[month - 1];
    if (month == 2 && is_leap(year))
        max_day = 29;
    if (day < 1 || day > max_day)
        return 0;
    return hour <= 23 && minute <= 59
        && second <= 59;
}

/* 1 when every present text value
   the fixed select reads is a
   valid stamp, 0 when one is not
   or the table carries no
   readable created column (a
   value that cannot be proven a
   stamp reads WRONG, never clean
   on no evidence), ESQLITE when
   the scan itself cannot run.
   NULL and non-text storage are
   skipped: they are the
   notnull/default and db-48
   verdicts, not this one's. */
static int created_stamp_ok(sqlite3 *db,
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
        if (sqlite3_column_type(st, 0)
                != SQLITE_TEXT)
            continue;
        const unsigned char *text =
            sqlite3_column_text(st, 0);
        int bytes =
            sqlite3_column_bytes(st, 0);
        if (!text || bytes < 0
                || !value_stamp_ok(
                       text, bytes)) {
            clean = 0;
            break;
        }
    }
    sqlite3_finalize(st);
    if (clean && rc != SQLITE_DONE)
        return TC_DB_CREATED_STAMP_GUARD_ESQLITE;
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
            == TC_DB_CREATED_STAMP_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_CREATED_STAMP_MISSING;
        return TC_DB_CREATED_STAMP_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_CREATED_STAMP_WRONG;
        return TC_DB_CREATED_STAMP_GUARD_OK;
    }
    int clean = created_stamp_ok(db,
                              select_sql);
    if (clean
            == TC_DB_CREATED_STAMP_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_CREATED_STAMP_CLEAN
        : TC_DB_CREATED_STAMP_WRONG;
    return TC_DB_CREATED_STAMP_GUARD_OK;
}

int tc_db_created_stamp_guard_check(
        sqlite3 *db,
        tc_db_created_stamp_guard *out) {
    if (!db || !out)
        return TC_DB_CREATED_STAMP_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *select_sql;
        size_t field_offset;
    } checks[] = {
        { "agents",
          "SELECT created FROM agents",
          offsetof(tc_db_created_stamp_guard,
                   agents) },
        { "rooms",
          "SELECT created FROM rooms",
          offsetof(tc_db_created_stamp_guard,
                   rooms) },
        { "tasks",
          "SELECT created FROM tasks",
          offsetof(tc_db_created_stamp_guard,
                   tasks) },
        { "messages",
          "SELECT created FROM messages",
          offsetof(tc_db_created_stamp_guard,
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
                != TC_DB_CREATED_STAMP_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_CREATED_STAMP_GUARD_ESQLITE;
        }
    }
    return TC_DB_CREATED_STAMP_GUARD_OK;
}

long tc_db_created_stamp_guard_problems(
        const tc_db_created_stamp_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_CREATED_STAMP_CLEAN) n++;
    if (guard->rooms
            != TC_DB_CREATED_STAMP_CLEAN) n++;
    if (guard->tasks
            != TC_DB_CREATED_STAMP_CLEAN) n++;
    if (guard->messages
            != TC_DB_CREATED_STAMP_CLEAN) n++;
    return n;
}
