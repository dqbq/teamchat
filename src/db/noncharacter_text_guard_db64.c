/* db noncharacter-text guard module
   (db-64): see
   noncharacter_text_guard_db64.h. */
#include "noncharacter_text_guard_db64.h"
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
   length, so no noncharacter
   encoding can
   hide behind another byte. */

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
        return TC_DB_NONCHARACTER_TEXT_GUARD_ESQLITE;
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
        return TC_DB_NONCHARACTER_TEXT_GUARD_ESQLITE;
    return found;
}

/* 1 when one present text value
   holds no noncharacter: the
   exact UTF-8 encodings refused
   are EF B7 90..AF
   (U+FDD0..U+FDEF), EF BF BE/BF
   (U+FFFE/U+FFFF) and the
   four-byte plane endings: a lead
   F0..F4, a second byte whose low
   nibble is F (8F, 9F, AF or BF),
   then BF BE/BF -- U+1FFFE up to
   U+10FFFF, and only those. The
   F0 second byte must reach 90
   and the F4 second byte must
   stay at 8F, so an overlong
   F0 8F BF BE and a past-maximum
   F4 9F BF BF stay db-50's
   invalid sequences, not this
   verdict. The neighbours pass:
   EF B7 8F/B0 (U+FDCF/U+FDF0),
   EF BF BD (U+FFFD), the same
   BF BD ending under a four-byte
   lead (U+1FFFD, U+10FFFD),
   EE 80 80 private-use U+E000,
   F3 A0 84.. variation selectors
   and F0-led emoji. A truncated
   trailing EF B7, or a last byte
   outside BE/BF, is not this
   verdict either. */
static int value_noncharacter_free(
        const unsigned char *text,
        int bytes) {
    for (int i = 0; i + 2 < bytes; i++) {
        if (text[i] == 0xef
                && ((text[i + 1] == 0xb7
                        && text[i + 2] >= 0x90
                        && text[i + 2] <= 0xaf)
                    || (text[i + 1] == 0xbf
                        && (text[i + 2] == 0xbe
                            || text[i + 2]
                                   == 0xbf))))
            return 0;
        if (i + 3 < bytes
                && text[i] >= 0xf0
                && text[i] <= 0xf4
                && (text[i + 1] & 0x0f) == 0x0f
                && text[i + 1] >= 0x80
                && text[i + 1] <= 0xbf
                && !(text[i] == 0xf0
                     && text[i + 1] < 0x90)
                && !(text[i] == 0xf4
                     && text[i + 1] > 0x8f)
                && text[i + 2] == 0xbf
                && (text[i + 3] == 0xbe
                    || text[i + 3] == 0xbf))
            return 0;
    }
    return 1;
}

/* 1 when no present text value
   the fixed select reads holds a
   noncharacter, 0 when one does
   or the table carries no
   readable TEXT column (a value
   that cannot be proven
   noncharacter-free reads WRONG,
   never
   clean on no
   evidence), ESQLITE when the
   scan itself cannot run. NULL
   and non-text storage are
   skipped: they are the
   notnull/default and db-48
   verdicts, not this one's. */
static int text_noncharacter_free(sqlite3 *db,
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
                    || !value_noncharacter_free(
                           text, bytes)) {
                clean = 0;
                break;
            }
        }
    }
    sqlite3_finalize(st);
    if (clean && rc != SQLITE_DONE)
        return TC_DB_NONCHARACTER_TEXT_GUARD_ESQLITE;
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
            == TC_DB_NONCHARACTER_TEXT_GUARD_ESQLITE)
        return found;
    if (!found) {
        *verdict = TC_DB_NONCHARACTER_TEXT_MISSING;
        return TC_DB_NONCHARACTER_TEXT_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_NONCHARACTER_TEXT_WRONG;
        return TC_DB_NONCHARACTER_TEXT_GUARD_OK;
    }
    int clean = text_noncharacter_free(db,
                              select_sql);
    if (clean
            == TC_DB_NONCHARACTER_TEXT_GUARD_ESQLITE)
        return clean;
    *verdict = clean
        ? TC_DB_NONCHARACTER_TEXT_CLEAN
        : TC_DB_NONCHARACTER_TEXT_WRONG;
    return TC_DB_NONCHARACTER_TEXT_GUARD_OK;
}

int tc_db_noncharacter_text_guard_check(
        sqlite3 *db,
        tc_db_noncharacter_text_guard *out) {
    if (!db || !out)
        return TC_DB_NONCHARACTER_TEXT_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *select_sql;
        size_t field_offset;
    } checks[] = {
        { "agents",
          "SELECT name,role,created"
          " FROM agents",
          offsetof(tc_db_noncharacter_text_guard,
                   agents) },
        { "rooms",
          "SELECT name,topic,created"
          " FROM rooms",
          offsetof(tc_db_noncharacter_text_guard,
                   rooms) },
        { "tasks",
          "SELECT task,status,created"
          " FROM tasks",
          offsetof(tc_db_noncharacter_text_guard,
                   tasks) },
        { "messages",
          "SELECT body,created"
          " FROM messages",
          offsetof(tc_db_noncharacter_text_guard,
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
                != TC_DB_NONCHARACTER_TEXT_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_NONCHARACTER_TEXT_GUARD_ESQLITE;
        }
    }
    return TC_DB_NONCHARACTER_TEXT_GUARD_OK;
}

long tc_db_noncharacter_text_guard_problems(
        const tc_db_noncharacter_text_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents
            != TC_DB_NONCHARACTER_TEXT_CLEAN) n++;
    if (guard->rooms
            != TC_DB_NONCHARACTER_TEXT_CLEAN) n++;
    if (guard->tasks
            != TC_DB_NONCHARACTER_TEXT_CLEAN) n++;
    if (guard->messages
            != TC_DB_NONCHARACTER_TEXT_CLEAN) n++;
    return n;
}
