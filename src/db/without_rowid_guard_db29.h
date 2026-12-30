/* db without-rowid guard module (db-29): read-only
   unexpected-WITHOUT-ROWID audit. db.c declares
   ordinary rowid tables: INTEGER PRIMARY KEY is
   the rowid alias, so ids auto-assign on NULL
   insert, every row carries a rowid, and the
   composite members key coexists with one. No
   other guard looks at storage class: PRAGMA
   table_info exposes name/type/notnull/default/pk
   but no rowid-ness, so the table/unique/notnull/
   default guards read a WITHOUT ROWID table as
   PRESENT, and the check/generated/conflict/
   autoincrement/strict/deferrable/collate guards
   each check one other facet, none of which the
   table option disturbs. So a hand-rebuilt
   canonical table declared WITHOUT ROWID passes
   every facet while semantics silently change:
   no rowid column, the primary key becomes a
   clustered index whose columns are implicitly
   NOT NULL, and a NULL id insert that db.c's
   tables auto-assign fails instead. Doctor calls
   such a database healthy. CREATE TABLE IF NOT
   EXISTS keeps such a table forever; nothing in
   the open path rewrites the option. SQLite
   exposes no pragma listing rowid-ness for a
   table, so this module scans the stored CREATE
   TABLE text in sqlite_master for the WITHOUT
   ROWID phrase as consecutive whole-word tokens
   outside string literals, quoted identifiers
   and comments: a default of 'without rowid', a
   quoted "without" column, or either word alone
   is not the option and must not taint the
   verdict. It only reports; it never creates,
   alters, or repairs. Caller owns the handle.
   Scope is the canonical five: WITHOUT ROWID on
   some other table is that table's own
   declaration, and the extra-table guard already
   counts the table. */
#ifndef TC_DB_WITHOUT_ROWID_GUARD_DB29_H
#define TC_DB_WITHOUT_ROWID_GUARD_DB29_H
#include <sqlite3.h>

/* Return codes for tc_db_without_rowid_guard_check. */
#define TC_DB_WITHOUT_ROWID_GUARD_OK       0
#define TC_DB_WITHOUT_ROWID_GUARD_EINVAL  (-1) /* NULL arg */
#define TC_DB_WITHOUT_ROWID_GUARD_ESQLITE (-2) /* query failed */

/* Per-table verdicts. Like the collate guard
   there is no PRESENT: the expected state is an
   absence, spelled CLEAN so an operator never
   reads "present" as good news about an option
   db.c never declared. */
#define TC_DB_WITHOUT_ROWID_CLEAN   1  /* table, no option */
#define TC_DB_WITHOUT_ROWID_MISSING 0  /* no object that name */
#define TC_DB_WITHOUT_ROWID_WRONG  (-1) /* view, or option */

/* Verdict for each table db.c is responsible for
   creating. WRONG covers a same-name view too: a
   view is not the table db.c intends, whatever it
   projects. Canonical names match
   case-insensitively, as SQLite itself resolves
   them, so a table created as AGENTS is judged on
   its own declaration, not read as missing. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_without_rowid_guard;

/* Fill *out with the verdicts. *out is zeroed
   first, so on failure every table reads MISSING
   rather than stale data. A database missing the
   tables entirely reports all MISSING, not an
   error. Read-only. */
int tc_db_without_rowid_guard_check(
        sqlite3 *db, tc_db_without_rowid_guard *out);

/* Count of tables not CLEAN, or -1 when guard is
   NULL. Zero means no canonical table declares
   WITHOUT ROWID. */
long tc_db_without_rowid_guard_problems(
        const tc_db_without_rowid_guard *guard);

#endif
