/* db extra-index guard module (db-19): see
   extra_index_guard.h. */
#include "extra_index_guard.h"
#include <stddef.h>
#include <string.h>

/* Table and index names below are fixed literals from
   db.c's schema. A name read back from the database under
   audit is only compared, or quote-escaped into a pragma
   by pragma_quoted below, never interpolated raw. */

/* One index db.c intends on a table. A named index
   (origin 'c') matches by name alone: its columns and
   uniqueness are the index guard's verdict, and matching
   shape here too would double-count one fault in doctor.
   An autoindex has no stable name to match, so it matches
   by origin plus exact key columns; each intended entry
   can be consumed once, so a second UNIQUE(name) minting
   a twin autoindex still reads as extra. */
typedef struct {
    const char *name;    /* NULL for an autoindex        */
    const char *origin;  /* 'c', 'u', or 'pk'            */
    const char *col0;
    const char *col1;    /* NULL when single-column      */
} intended_index;

typedef struct {
    const char *table;
    size_t field_offset;
    const intended_index *intended;
    size_t intended_count;
} table_spec;

static const intended_index agents_intended[] = {
    { NULL, "u", "name", NULL },
};
static const intended_index rooms_intended[] = {
    { NULL, "u", "name", NULL },
};
static const intended_index members_intended[] = {
    { NULL, "pk", "room_id", "agent_id" },
    { "idx_members_agent", "c", NULL, NULL },
};
static const intended_index tasks_intended[] = {
    { "idx_tasks_room", "c", NULL, NULL },
};
static const intended_index messages_intended[] = {
    { "idx_messages_room", "c", NULL, NULL },
};

static int text_is(const unsigned char *text, const char *want) {
    return text && strcmp((const char *)text, want) == 0;
}

/* SQLite identifiers are case-insensitive, so an index
   created as IDX_TASKS_ROOM is the intended index, and a
   UNIQUE(NAME) autoindex column reads back as written. */
static int text_is_ci(const char *text, const char *want) {
    if (!text || !want) return 0;
    for (;; text++, want++) {
        char a = *text, b = *want;
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
        if (a != b) return 0;
        if (a == '\0') return 1;
    }
}

/* 1 when an object named table exists with *is_table set,
   0 when absent, ESQLITE on query failure. A view is not
   the table db.c intends and carries no indexes to audit,
   so it must not pass as CLEAN. */
static int find_object(sqlite3 *db, const char *table,
                       int *is_table) {
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "SELECT type FROM sqlite_master WHERE name=?1",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_EXTRA_INDEX_GUARD_ESQLITE;
    sqlite3_bind_text(st, 1, table, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(st);
    int found = (rc == SQLITE_ROW);
    if (found)
        *is_table = text_is(sqlite3_column_text(st, 0), "table");
    sqlite3_finalize(st);
    if (!found && rc != SQLITE_DONE)
        return TC_DB_EXTRA_INDEX_GUARD_ESQLITE;
    return found;
}

/* Key columns of index name, copied out. Returns the key
   count, or -1 on query failure. A count above the buffer,
   an expression key (NULL name), or an over-long column
   name yields a count no intended autoindex can match,
   which is the safe direction: it reads as extra. */
/* Build "PRAGMA <pragma>('<name>')" into buf, doubling
   any quote in name. Returns 0, or -1 when it cannot fit:
   an over-long name is never an intended index, so the
   caller treats that as extra, not as a query failure. */
static int pragma_quoted(char *buf, size_t size,
                         const char *pragma, const char *name) {
    size_t at = 0;
    const char *parts[3] = { "PRAGMA ", pragma, "('" };
    for (int i = 0; i < 3; i++) {
        size_t n = strlen(parts[i]);
        if (at + n + 1 > size) return -1;
        memcpy(buf + at, parts[i], n);
        at += n;
    }
    for (const char *c = name; *c; c++) {
        if (at + 4 > size) return -1;
        buf[at++] = *c;
        if (*c == '\'') buf[at++] = *c;
    }
    if (at + 3 > size) return -1;
    buf[at++] = '\'';
    buf[at++] = ')';
    buf[at] = '\0';
    return 0;
}

static int key_columns(sqlite3 *db, const char *index,
                       char cols[][32], int max_cols) {
    char sql[192];
    if (pragma_quoted(sql, sizeof sql, "index_xinfo", index))
        return max_cols + 1;
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL)
            != SQLITE_OK)
        return -1;
    int count = 0, rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (sqlite3_column_int(st, 5) == 0) continue;
        const unsigned char *name = sqlite3_column_text(st, 2);
        if (count < max_cols && name
                && strlen((const char *)name) < 32)
            strcpy(cols[count], (const char *)name);
        else if (count < max_cols)
            cols[count][0] = '\0';
        count++;
    }
    sqlite3_finalize(st);
    return rc == SQLITE_DONE ? count : -1;
}

/* 1 when this index_list row is an unconsumed intended
   index of the table, consuming it; 0 when extra;
   ESQLITE on query failure. */
static int consume_intended(sqlite3 *db,
                            const table_spec *spec,
                            int *used, const char *name,
                            int unique, const char *origin,
                            int partial) {
    for (size_t i = 0; i < spec->intended_count; i++) {
        const intended_index *want = &spec->intended[i];
        if (used[i] || !text_is_ci(origin, want->origin))
            continue;
        if (want->name) {
            if (text_is_ci(name, want->name)) {
                used[i] = 1;
                return 1;
            }
            continue;
        }
        /* Autoindex: exact shape or it is not db.c's. */
        if (!unique || partial) continue;
        char cols[2][32];
        int n = key_columns(db, name, cols, 2);
        if (n < 0) return TC_DB_EXTRA_INDEX_GUARD_ESQLITE;
        int want_n = want->col1 ? 2 : 1;
        if (n == want_n && text_is_ci(cols[0], want->col0)
                && (!want->col1
                    || text_is_ci(cols[1], want->col1))) {
            used[i] = 1;
            return 1;
        }
    }
    return 0;
}

static int check_one(sqlite3 *db, const table_spec *spec,
                     int *verdict) {
    int is_table = 0;
    int found = find_object(db, spec->table, &is_table);
    if (found == TC_DB_EXTRA_INDEX_GUARD_ESQLITE) return found;
    if (!found) {
        *verdict = TC_DB_EXTRA_INDEX_MISSING;
        return TC_DB_EXTRA_INDEX_GUARD_OK;
    }
    if (!is_table) {
        *verdict = TC_DB_EXTRA_INDEX_WRONG;
        return TC_DB_EXTRA_INDEX_GUARD_OK;
    }
    char sql[64];
    if (pragma_quoted(sql, sizeof sql, "index_list",
                      spec->table))
        return TC_DB_EXTRA_INDEX_GUARD_ESQLITE;
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL)
            != SQLITE_OK)
        return TC_DB_EXTRA_INDEX_GUARD_ESQLITE;
    int used[2] = { 0, 0 };
    int extra = 0, rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        const unsigned char *name = sqlite3_column_text(st, 1);
        const unsigned char *origin = sqlite3_column_text(st, 3);
        int consumed = consume_intended(
            db, spec, used,
            name ? (const char *)name : "",
            sqlite3_column_int(st, 2),
            origin ? (const char *)origin : "",
            sqlite3_column_int(st, 4));
        if (consumed == TC_DB_EXTRA_INDEX_GUARD_ESQLITE) {
            sqlite3_finalize(st);
            return consumed;
        }
        if (!consumed) extra = 1;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE)
        return TC_DB_EXTRA_INDEX_GUARD_ESQLITE;
    *verdict = extra ? TC_DB_EXTRA_INDEX_WRONG
                     : TC_DB_EXTRA_INDEX_CLEAN;
    return TC_DB_EXTRA_INDEX_GUARD_OK;
}

int tc_db_extra_index_guard_check(sqlite3 *db,
                                  tc_db_extra_index_guard *out) {
    if (!db || !out) return TC_DB_EXTRA_INDEX_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    static const table_spec checks[] = {
        { "agents", offsetof(tc_db_extra_index_guard, agents),
          agents_intended, 1 },
        { "rooms", offsetof(tc_db_extra_index_guard, rooms),
          rooms_intended, 1 },
        { "members", offsetof(tc_db_extra_index_guard, members),
          members_intended, 2 },
        { "tasks", offsetof(tc_db_extra_index_guard, tasks),
          tasks_intended, 1 },
        { "messages", offsetof(tc_db_extra_index_guard, messages),
          messages_intended, 1 },
    };
    for (size_t i = 0; i < sizeof checks / sizeof checks[0]; i++) {
        int *field = (int *)((char *)out + checks[i].field_offset);
        if (check_one(db, &checks[i], field)
                != TC_DB_EXTRA_INDEX_GUARD_OK) {
            memset(out, 0, sizeof *out);
            return TC_DB_EXTRA_INDEX_GUARD_ESQLITE;
        }
    }
    return TC_DB_EXTRA_INDEX_GUARD_OK;
}

long tc_db_extra_index_guard_problems(
        const tc_db_extra_index_guard *guard) {
    if (!guard) return -1;
    long n = 0;
    if (guard->agents != TC_DB_EXTRA_INDEX_CLEAN) n++;
    if (guard->rooms != TC_DB_EXTRA_INDEX_CLEAN) n++;
    if (guard->members != TC_DB_EXTRA_INDEX_CLEAN) n++;
    if (guard->tasks != TC_DB_EXTRA_INDEX_CLEAN) n++;
    if (guard->messages != TC_DB_EXTRA_INDEX_CLEAN) n++;
    return n;
}
