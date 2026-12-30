/* db index-include guard module
   (db-44): see
   index_include_guard_db44.h. */
#include "index_include_guard_db44.h"
#include <stddef.h>
#include <string.h>

/* All table/index names below are
   fixed literals from db.c's schema;
   no identifier is ever taken from
   caller input or from the database
   under audit, so the PRAGMA
   strings need no quoting or
   binding (PRAGMA does not accept
   bound parameters for identifiers
   anyway). Names read back are only
   compared. */

/* SQLite identifiers are
   case-insensitive, so an index
   created as IDX_TASKS_ROOM is the
   canonical index. */
static int text_is_ci(const unsigned char *text,
                      const char *want) {
    if (!text) return 0;
    const char *got = (const char *)text;
    for (;; got++, want++) {
        char a = *got, b = *want;
        if (a >= 'A' && a <= 'Z')
            a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z')
            b = (char)(b - 'A' + 'a');
        if (a != b) return 0;
        if (a == '\0') return 1;
    }
}

static int pragma_stmt(sqlite3 *db,
                       const char *pragma,
                       const char *name,
                       sqlite3_stmt **st) {
    char sql[64];
    size_t p = strlen(pragma), n = strlen(name);
    if (p + n + 10 >= sizeof sql)
        return TC_DB_INDEX_INCLUDE_GUARD_ESQLITE;
    memcpy(sql, "PRAGMA ", 7);
    memcpy(sql + 7, pragma, p);
    sql[7 + p] = '(';
    memcpy(sql + 8 + p, name, n);
    memcpy(sql + 8 + p + n, ")", 2);
    if (sqlite3_prepare_v2(db, sql, -1, st, NULL)
            != SQLITE_OK)
        return TC_DB_INDEX_INCLUDE_GUARD_ESQLITE;
    return TC_DB_INDEX_INCLUDE_GUARD_OK;
}

static int check_one(sqlite3 *db, const char *table,
                     const char *index_name,
                     int *verdict) {
    /* Existence first, on the index's
       own table: PRAGMA index_xinfo
       alone would happily judge a
       same-name index squatting on
       another table. */
    sqlite3_stmt *st = NULL;
    if (pragma_stmt(db, "index_list", table, &st)
            != TC_DB_INDEX_INCLUDE_GUARD_OK)
        return TC_DB_INDEX_INCLUDE_GUARD_ESQLITE;
    *verdict = TC_DB_INDEX_INCLUDE_MISSING;
    int rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (text_is_ci(sqlite3_column_text(st, 1),
                       index_name)) {
            *verdict = TC_DB_INDEX_INCLUDE_CLEAN;
            break;
        }
    }
    sqlite3_finalize(st);
    if (*verdict == TC_DB_INDEX_INCLUDE_MISSING) {
        if (rc != SQLITE_DONE)
            return TC_DB_INDEX_INCLUDE_GUARD_ESQLITE;
        return TC_DB_INDEX_INCLUDE_GUARD_OK;
    }
    /* PRAGMA index_xinfo columns:
       seqno, cid, name, desc, coll,
       key. A non-key row (key=0,
       column 5) with a real column id
       (cid >= 0, column 1) is an
       INCLUDE payload column: the
       only other non-key row is the
       rowid (cid=-1) every rowid-table
       index carries, which db.c's
       declaration implies. Key rows
       are not re-judged here: the
       index guard owns name, unique
       and columns, the partial guard
       the predicate, the DESC guard
       the direction and the
       index-collate guard the key
       collation. */
    if (pragma_stmt(db, "index_xinfo", index_name,
                    &st)
            != TC_DB_INDEX_INCLUDE_GUARD_OK)
        return TC_DB_INDEX_INCLUDE_GUARD_ESQLITE;
    long keys = 0;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (sqlite3_column_count(st) <= 5) {
            *verdict = TC_DB_INDEX_INCLUDE_WRONG;
            continue;
        }
        if (sqlite3_column_int(st, 5) != 0) {
            keys++;
        } else if (sqlite3_column_int(st, 1) >= 0) {
            *verdict = TC_DB_INDEX_INCLUDE_WRONG;
        }
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE)
        return TC_DB_INDEX_INCLUDE_GUARD_ESQLITE;
    /* An existing index reporting no
       readable key rows cannot be
       proven payload-free: WRONG,
       never a clean verdict on no
       evidence. */
    if (keys == 0)
        *verdict = TC_DB_INDEX_INCLUDE_WRONG;
    return TC_DB_INDEX_INCLUDE_GUARD_OK;
}

int tc_db_index_include_guard_check(
        sqlite3 *db,
        tc_db_index_include_guard *out) {
    if (!db || !out)
        return TC_DB_INDEX_INCLUDE_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const struct {
        const char *table;
        const char *index_name;
        size_t field_offset;
    } checks[] = {
        { "messages", "idx_messages_room",
          offsetof(tc_db_index_include_guard,
                   messages_room) },
        { "tasks", "idx_tasks_room",
          offsetof(tc_db_index_include_guard,
                   tasks_room) },
        { "members", "idx_members_agent",
          offsetof(tc_db_index_include_guard,
                   members_agent) },
    };
    for (size_t i = 0;
         i < sizeof checks / sizeof checks[0]; i++) {
        int *field =
            (int *)((char *)out
                    + checks[i].field_offset);
        if (check_one(db, checks[i].table,
                      checks[i].index_name, field)
                != TC_DB_INDEX_INCLUDE_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_INDEX_INCLUDE_GUARD_ESQLITE;
        }
    }
    return TC_DB_INDEX_INCLUDE_GUARD_OK;
}

long tc_db_index_include_guard_problems(
        const tc_db_index_include_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->messages_room
            != TC_DB_INDEX_INCLUDE_CLEAN) n++;
    if (guard->tasks_room
            != TC_DB_INDEX_INCLUDE_CLEAN) n++;
    if (guard->members_agent
            != TC_DB_INDEX_INCLUDE_CLEAN) n++;
    return n;
}
