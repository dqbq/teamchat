/* db future-created guard module
   (db-55): see
   future_created_guard_db55.h. */
#include "future_created_guard_db55.h"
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
        return TC_DB_FUTURE_CREATED_GUARD_ESQLITE;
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
        return TC_DB_FUTURE_CREATED_GUARD_ESQLITE;
    return found;
}

/* The audit clock: CURRENT_TIMESTAMP
   in the exact stored UTC shape,
   read once so every table is
   judged against the same second.
   1 on success with now filled
   (19 bytes plus NUL), ESQLITE
   when the clock cannot be read
   in that shape -- a boundary
   that cannot be proven reads as
   an error, never as clean. */
static int read_now(sqlite3 *db, char now[20]) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT CURRENT_TIMESTAMP",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_FUTURE_CREATED_GUARD_ESQLITE;
    int ok = 0;
    if (sqlite3_step(st) == SQLITE_ROW
            && sqlite3_column_type(st, 0)
                   == SQLITE_TEXT
            && sqlite3_column_bytes(st, 0) == 19) {
        const unsigned char *text =
            sqlite3_column_text(st, 0);
        if (text) {
            memcpy(now, text, 19);
            now[19] = '\0';
            ok = 1;
        }
    }
    sqlite3_finalize(st);
    return ok ? 1
        : TC_DB_FUTURE_CREATED_GUARD_ESQLITE;
}

/* 1 when one present text value is
   in the exact stored stamp shape
   "YYYY-MM-DD HH:MM:SS" (digits
   and separators only; whether
   the date is calendar-real is
   db-53's verdict) and strictly
   after now. Both sides share
   the fixed-width shape, so byte
   order is time order. A stamp
   equal to the audit second is
   the default's own output and
   stays clean; a malformed value
   is not judged here at all. */
static int value_future(
        const unsigned char *text,
        int bytes, const char now[20]) {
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
    return memcmp(text, now, 19) > 0;
}

/* 1 when no present text value the
   fixed select reads is stamped
   after now, 0 when one is or
   the table carries no readable
   created column (a value that
   cannot be proven present-or-past
   reads WRONG, never clean on no
   evidence), ESQLITE when the
   scan itself cannot run. NULL
   and non-text storage are
   skipped: they are the
   notnull/default and db-48
   verdicts, not this one's. */
static int future_created_ok(
        sqlite3 *db, const char *select_sql,
        const char now[20]) {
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
        if (!text || bytes < 0) {
            clean = 0;
            break;
        }
        if (value_future(text, bytes, now)) {
            clean = 0;
            break;
        }
    }
    sqlite3_finalize(st);
    if (clean && rc != SQLITE_DONE)
        return TC_DB_FUTURE_CREATED_GUARD_ESQLITE;
    return clean;
}

static int check_one(sqlite3 *db,
                     const char *table,
                     const char *select_sql,
                     const char now[20],
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, table,
                            &is_table);
    if (found
            == TC_DB_FUTURE_CREATED_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_FUTURE_CREATED_MISSING;
        return TC_DB_FUTURE_CREATED_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_FUTURE_CREATED_WRONG;
        return TC_DB_FUTURE_CREATED_GUARD_OK;
    }
    int clean = future_created_ok(db,
                                  select_sql,
                                  now);
    if (clean
            == TC_DB_FUTURE_CREATED_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_FUTURE_CREATED_CLEAN
        : TC_DB_FUTURE_CREATED_WRONG;
    return TC_DB_FUTURE_CREATED_GUARD_OK;
}

int tc_db_future_created_guard_check(
        sqlite3 *db,
        tc_db_future_created_guard *out) {
    if (!db || !out)
        return TC_DB_FUTURE_CREATED_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    char now[20];
    if (read_now(db, now)
            == TC_DB_FUTURE_CREATED_GUARD_ESQLITE)
        return TC_DB_FUTURE_CREATED_GUARD_ESQLITE;
    static const struct {
        const char *table;
        const char *select_sql;
        size_t field_offset;
    } checks[] = {
        { "agents",
          "SELECT created FROM agents",
          offsetof(tc_db_future_created_guard,
                   agents) },
        { "rooms",
          "SELECT created FROM rooms",
          offsetof(tc_db_future_created_guard,
                   rooms) },
        { "tasks",
          "SELECT created FROM tasks",
          offsetof(tc_db_future_created_guard,
                   tasks) },
        { "messages",
          "SELECT created FROM messages",
          offsetof(tc_db_future_created_guard,
                   messages) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0];
         i++) {
        int *field = (int *)((char *)out
            + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].select_sql,
                      now, field)
                != TC_DB_FUTURE_CREATED_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_FUTURE_CREATED_GUARD_ESQLITE;
        }
    }
    return TC_DB_FUTURE_CREATED_GUARD_OK;
}

long tc_db_future_created_guard_problems(
        const tc_db_future_created_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_FUTURE_CREATED_CLEAN) n++;
    if (guard->rooms
            != TC_DB_FUTURE_CREATED_CLEAN) n++;
    if (guard->tasks
            != TC_DB_FUTURE_CREATED_CLEAN) n++;
    if (guard->messages
            != TC_DB_FUTURE_CREATED_CLEAN) n++;
    return n;
}
