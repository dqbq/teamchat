/* db bidi-text guard module
   (db-62): see
   bidi_text_guard_db62.h. */
#include "bidi_text_guard_db62.h"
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
   length, so no bidi triple can
hide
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
        return TC_DB_BIDI_TEXT_GUARD_ESQLITE;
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
        return TC_DB_BIDI_TEXT_GUARD_ESQLITE;
    return found;
}

/* 1 when one present text value
   holds no bidi control: the
   exact UTF-8 encodings refused
   are E2 80 AA..AE (U+202A to
   U+202E, LRE/RLE/PDF/LRO/RLO)
   and E2 81 A6..A9 (U+2066 to
   U+2069, LRI/RLI/FSI/PDI), so
   those triples -- and only
   those -- are refused. The
   neighbours under the same
   leads pass: E2 80 A8/A9 line
   and paragraph separators,
   E2 80 AF narrow NBSP, E2 81 A5
   and E2 81 AA, and the E2 80
   8C..8F joiner/mark family
   (ZWNJ, ZWJ, LRM, RLM) Bangla
   and mixed-direction lines
   legitimately carry. Every
   other byte is another
   verdict's payload. A truncated
   trailing E2 80 has no third
   byte to judge and is db-50's
   truncated sequence. */
static int value_bidi_free(
        const unsigned char *text,
        int bytes) {
    for (int i = 0; i + 2 < bytes; i++) {
        if (text[i] != 0xe2)
            continue;
        if (text[i + 1] == 0x80
                && text[i + 2] >= 0xaa
                && text[i + 2] <= 0xae)
            return 0;
        if (text[i + 1] == 0x81
                && text[i + 2] >= 0xa6
                && text[i + 2] <= 0xa9)
            return 0;
    }
    return 1;
}

/* 1 when no present text value
   the fixed select reads holds a
   bidi control, 0 when one does
   or the table carries no
   readable TEXT column (a value
   that cannot be proven
   bidi-free reads WRONG, never
   clean on no
   evidence), ESQLITE when the
   scan itself cannot run. NULL
   and non-text storage are
   skipped: they are the
   notnull/default and db-48
   verdicts, not this one's. */
static int text_bidi_free(sqlite3 *db,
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
                    || !value_bidi_free(
                           text, bytes)) {
                clean = 0;
                break;
            }
        }
    }
    sqlite3_finalize(st);
    if (clean && rc != SQLITE_DONE)
        return TC_DB_BIDI_TEXT_GUARD_ESQLITE;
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
            == TC_DB_BIDI_TEXT_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_BIDI_TEXT_MISSING;
        return TC_DB_BIDI_TEXT_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_BIDI_TEXT_WRONG;
        return TC_DB_BIDI_TEXT_GUARD_OK;
    }
    int clean = text_bidi_free(db,
                              select_sql);
    if (clean
            == TC_DB_BIDI_TEXT_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_BIDI_TEXT_CLEAN
        : TC_DB_BIDI_TEXT_WRONG;
    return TC_DB_BIDI_TEXT_GUARD_OK;
}

int tc_db_bidi_text_guard_check(
        sqlite3 *db,
        tc_db_bidi_text_guard *out) {
    if (!db || !out)
        return TC_DB_BIDI_TEXT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *select_sql;
        size_t field_offset;
    } checks[] = {
        { "agents",
          "SELECT name,role,created"
          " FROM agents",
          offsetof(tc_db_bidi_text_guard,
                   agents) },
        { "rooms",
          "SELECT name,topic,created"
          " FROM rooms",
          offsetof(tc_db_bidi_text_guard,
                   rooms) },
        { "tasks",
          "SELECT task,status,created"
          " FROM tasks",
          offsetof(tc_db_bidi_text_guard,
                   tasks) },
        { "messages",
          "SELECT body,created"
          " FROM messages",
          offsetof(tc_db_bidi_text_guard,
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
                != TC_DB_BIDI_TEXT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_BIDI_TEXT_GUARD_ESQLITE;
        }
    }
    return TC_DB_BIDI_TEXT_GUARD_OK;
}

long tc_db_bidi_text_guard_problems(
        const tc_db_bidi_text_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_BIDI_TEXT_CLEAN) n++;
    if (guard->rooms
            != TC_DB_BIDI_TEXT_CLEAN) n++;
    if (guard->tasks
            != TC_DB_BIDI_TEXT_CLEAN) n++;
    if (guard->messages
            != TC_DB_BIDI_TEXT_CLEAN) n++;
    return n;
}
