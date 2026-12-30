/* db deprecated-format-text
   guard module (db-72): see
   deprecated_format_text_guard_db72.h. */
#include "deprecated_format_text_guard_db72.h"
#include <stddef.h>
#include <string.h>

/* All table names and select
   queries below are fixed
   literals from db.c's schema;
   no identifier is ever taken
   from caller input or from the
   database under audit, and
   nothing read back is executed.
   Values are judged by byte
   length, never by C string
   length, so no deprecated
   format encoding can hide
   behind another byte. */

/* 1 when an object named table
   exists with *is_table set, 0
   when absent, ESQLITE on query
   failure. A view can report
   TEXT columns just like a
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
        return
            TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_ESQLITE;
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
        return
            TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_ESQLITE;
    return found;
}

/* 1 when one present text value
   holds no deprecated format
   character: the exact UTF-8
   encodings refused are
   E2 81 AA to E2 81 AF
   (U+206A-U+206F). A truncated
   form such as a trailing
   E2 81 stays db-50's invalid
   UTF-8, not this verdict.
   The neighbours pass here:
   E2 81 A0 (U+2060 word
   joiner, db-66's), E2 81 A1
   ..A4 (U+2061-U+2064
   invisible operators,
   db-71's), E2 81 A5 (U+2065
   unassigned), E2 81 A6..A9
   (U+2066-U+2069 bidi
   isolates, db-62's), E2 81 B0
   (U+2070 superscript zero),
   C2 A0 (U+00A0), tab/LF/CR
   bytes, Bangla text and
   F0-led emoji. */
static int value_deprecated_format_free(
        const unsigned char *text,
        int bytes) {
    for (int i = 0; i + 2 < bytes; i++) {
        if (text[i] == 0xe2
                && text[i + 1] == 0x81
                && text[i + 2] >= 0xaa
                && text[i + 2] <= 0xaf)
            return 0;
    }
    return 1;
}

/* 1 when no present text value
   the fixed select reads holds an
   deprecated format, 0 when
   one does or the table carries
   no readable TEXT column (a
   value that cannot be proven
   deprecated-format-free
   reads WRONG,
   never clean on no evidence),
   ESQLITE when the scan itself
   cannot run. NULL and non-text
   storage are skipped: they are
   the notnull/default and db-48
   verdicts, not this one's. */
static int text_deprecated_format_free(sqlite3 *db,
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
                    || !value_deprecated_format_free(
                           text, bytes)) {
                clean = 0;
                break;
            }
        }
    }
    sqlite3_finalize(st);
    if (clean && rc != SQLITE_DONE)
        return
            TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_ESQLITE;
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
            ==
            TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_DEPRECATED_FORMAT_TEXT_MISSING;
        return TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_DEPRECATED_FORMAT_TEXT_WRONG;
        return TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_OK;
    }
    int clean = text_deprecated_format_free(db,
                              select_sql);
    if (clean
            ==
            TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_DEPRECATED_FORMAT_TEXT_CLEAN
        : TC_DB_DEPRECATED_FORMAT_TEXT_WRONG;
    return TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_OK;
}

int tc_db_deprecated_format_text_guard_check(
        sqlite3 *db,
        tc_db_deprecated_format_text_guard *out) {
    if (!db || !out)
        return TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *select_sql;
        size_t field_offset;
    } checks[] = {
        { "agents",
          "SELECT name,role,created"
          " FROM agents",
          offsetof(tc_db_deprecated_format_text_guard,
                   agents) },
        { "rooms",
          "SELECT name,topic,created"
          " FROM rooms",
          offsetof(tc_db_deprecated_format_text_guard,
                   rooms) },
        { "tasks",
          "SELECT task,status,created"
          " FROM tasks",
          offsetof(tc_db_deprecated_format_text_guard,
                   tasks) },
        { "messages",
          "SELECT body,created"
          " FROM messages",
          offsetof(tc_db_deprecated_format_text_guard,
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
                !=
                TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return
                TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_ESQLITE;
        }
    }
    return TC_DB_DEPRECATED_FORMAT_TEXT_GUARD_OK;
}

long tc_db_deprecated_format_text_guard_problems(
        const tc_db_deprecated_format_text_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_DEPRECATED_FORMAT_TEXT_CLEAN) n++;
    if (guard->rooms
            != TC_DB_DEPRECATED_FORMAT_TEXT_CLEAN) n++;
    if (guard->tasks
            != TC_DB_DEPRECATED_FORMAT_TEXT_CLEAN) n++;
    if (guard->messages
            != TC_DB_DEPRECATED_FORMAT_TEXT_CLEAN) n++;
    return n;
}
