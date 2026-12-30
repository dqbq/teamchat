/* db task-status guard module
   (db-54): see
   task_status_guard_db54.h. */
#include "task_status_guard_db54.h"
#include <stddef.h>
#include <string.h>

/* The select query below is a fixed
   literal from the schema; no
   identifier is ever taken from
   caller input or from the
   database under audit, and
   nothing read back is executed.
   Values are judged by byte
   length, never by C string
   length, so no trailing byte
   can hide behind a NUL. */

/* 1 when an object named tasks
   exists with *is_table set, 0
   when absent, ESQLITE on query
   failure. A view can report a
   status column just like a
   table, so existence alone
   cannot tell them apart. */
static int find_tasks(sqlite3 *db,
                      int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM"
            " sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_TASK_STATUS_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, "tasks", -1,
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
        return TC_DB_TASK_STATUS_GUARD_ESQLITE;
    return found;
}

/* 1 when one present text value is
   a spelling in the closed stored
   vocabulary: 'assigned' (schema
   default), 'working', 'blocked'
   and 'done' (the task-status
   command), 'order' (the server
   kind marker on an owner order)
   and 'received' (the page badge
   spelling of that same state).
   Case, padding and trailing junk
   all fail; nothing is folded,
   trimmed or guessed. */
static int value_status_ok(
        const unsigned char *text,
        int bytes) {
    static const char *const vocab[] = {
        "assigned", "working", "blocked",
        "done", "order", "received"
    };
    for (size_t i = 0;
         i < sizeof vocab / sizeof vocab[0];
         i++) {
        size_t want = strlen(vocab[i]);
        if (bytes >= 0
                && (size_t)bytes == want
                && memcmp(text, vocab[i],
                          want) == 0)
            return 1;
    }
    return 0;
}

/* 1 when every present text status
   is in the vocabulary, 0 when one
   is not or tasks carries no
   readable status column (a value
   that cannot be proven known
   reads WRONG, never clean on no
   evidence), ESQLITE when the scan
   itself cannot run. NULL and
   non-text storage are skipped:
   they are the notnull/default and
   db-48 verdicts, not this one's. */
static int task_status_ok(sqlite3 *db) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT status FROM tasks",
            -1, &st, NULL) != SQLITE_OK)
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
                || !value_status_ok(
                       text, bytes)) {
            clean = 0;
            break;
        }
    }
    sqlite3_finalize(st);
    if (clean && rc != SQLITE_DONE)
        return TC_DB_TASK_STATUS_GUARD_ESQLITE;
    return clean;
}

int tc_db_task_status_guard_check(
        sqlite3 *db,
        tc_db_task_status_guard *out) {
    if (!db || !out)
        return TC_DB_TASK_STATUS_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    int is_table = 0;
    int found = find_tasks(db, &is_table);
    if (found
            == TC_DB_TASK_STATUS_GUARD_ESQLITE)
        return found;
    if (!found) {
        out->tasks = TC_DB_TASK_STATUS_MISSING;
        return TC_DB_TASK_STATUS_GUARD_OK;
    }
    if (!is_table) {
        out->tasks = TC_DB_TASK_STATUS_WRONG;
        return TC_DB_TASK_STATUS_GUARD_OK;
    }
    int clean = task_status_ok(db);
    if (clean
            == TC_DB_TASK_STATUS_GUARD_ESQLITE) {
        memset(out, 0, sizeof *out);
        return clean;
    }
    out->tasks = clean
        ? TC_DB_TASK_STATUS_CLEAN
        : TC_DB_TASK_STATUS_WRONG;
    return TC_DB_TASK_STATUS_GUARD_OK;
}

long tc_db_task_status_guard_problems(
        const tc_db_task_status_guard *guard) {
    if (!guard) return -1;
    return guard->tasks
        != TC_DB_TASK_STATUS_CLEAN;
}
