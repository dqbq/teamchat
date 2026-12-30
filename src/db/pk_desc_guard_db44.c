/* db pk-desc guard module
   (db-44): see pk_desc_guard_db44.h. */
#include "pk_desc_guard_db44.h"
#include <stddef.h>
#include <string.h>

/* The table name below is a fixed
   literal from db.c's schema. The
   pk autoindex name is read back
   from the database under audit, so
   it is only ever quote-escaped
   into a PRAGMA string, never
   interpolated raw (PRAGMA does not
   accept bound parameters for
   identifiers anyway). */

/* Build "PRAGMA <pragma>('<name>')"
   into buf, doubling any quote in
   name. Returns 0, or -1 when it
   cannot fit: an over-long name
   cannot be proven ascending, so
   the caller reads it WRONG, not a
   query failure. */
static int pragma_quoted(char *buf, size_t size,
                         const char *pragma,
                         const char *name) {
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

int tc_db_pk_desc_guard_check(
        sqlite3 *db,
        tc_db_pk_desc_guard *out) {
    if (!db || !out)
        return TC_DB_PK_DESC_GUARD_EINVAL;
    memset(out, 0, sizeof *out);
    out->members = TC_DB_PK_DESC_MISSING;
    /* Find the primary-key autoindex:
       PRAGMA index_list columns are
       seq, name, unique, origin,
       partial; origin 'pk' marks the
       PRIMARY KEY constraint. A
       missing members table simply
       lists no indexes. */
    sqlite3_stmt *st = NULL;
    if (sqlite3_prepare_v2(db,
            "PRAGMA index_list('members')",
            -1, &st, NULL) != SQLITE_OK)
        return TC_DB_PK_DESC_GUARD_ESQLITE;
    char pk_name[128];
    pk_name[0] = '\0';
    int found = 0, rc;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        const unsigned char *origin =
            sqlite3_column_text(st, 3);
        if (!origin
                || strcmp((const char *)origin,
                          "pk") != 0)
            continue;
        const unsigned char *name =
            sqlite3_column_text(st, 1);
        found++;
        if (name && strlen((const char *)name)
                < sizeof pk_name)
            strcpy(pk_name, (const char *)name);
        else
            pk_name[0] = '\0';
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE)
        return TC_DB_PK_DESC_GUARD_ESQLITE;
    if (found == 0)
        return TC_DB_PK_DESC_GUARD_OK;
    /* More than one pk autoindex, or a
       name that cannot be read back,
       cannot be proven ascending. */
    if (found != 1 || pk_name[0] == '\0') {
        out->members = TC_DB_PK_DESC_WRONG;
        return TC_DB_PK_DESC_GUARD_OK;
    }
    /* PRAGMA index_xinfo columns:
       seqno, cid, name, desc, coll,
       key. The desc flag (column 3) on
       key rows (column 5) is the whole
       audit: key columns are the table
       and extra-index guards' verdicts
       and collation the collate
       guard's, so none of those are
       re-judged here. Non-key rows
       (the rowid tail) carry no key
       direction. */
    char sql[192];
    if (pragma_quoted(sql, sizeof sql,
                      "index_xinfo", pk_name)) {
        out->members = TC_DB_PK_DESC_WRONG;
        return TC_DB_PK_DESC_GUARD_OK;
    }
    if (sqlite3_prepare_v2(db, sql, -1, &st, NULL)
            != SQLITE_OK)
        return TC_DB_PK_DESC_GUARD_ESQLITE;
    long keys = 0;
    int verdict = TC_DB_PK_DESC_CLEAN;
    while ((rc = sqlite3_step(st)) == SQLITE_ROW) {
        if (sqlite3_column_count(st) <= 5) {
            verdict = TC_DB_PK_DESC_WRONG;
            continue;
        }
        if (sqlite3_column_int(st, 5) == 0)
            continue;
        keys++;
        if (sqlite3_column_int(st, 3) != 0)
            verdict = TC_DB_PK_DESC_WRONG;
    }
    sqlite3_finalize(st);
    if (rc != SQLITE_DONE)
        return TC_DB_PK_DESC_GUARD_ESQLITE;
    /* A pk autoindex reporting no
       readable key rows cannot be
       proven ascending: WRONG, never a
       clean verdict on no evidence. */
    if (keys == 0)
        verdict = TC_DB_PK_DESC_WRONG;
    out->members = verdict;
    return TC_DB_PK_DESC_GUARD_OK;
}

long tc_db_pk_desc_guard_problems(
        const tc_db_pk_desc_guard *guard) {
    if (!guard) return -1;
    return guard->members
               != TC_DB_PK_DESC_CLEAN ? 1 : 0;
}
