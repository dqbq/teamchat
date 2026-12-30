/* db check guard module (db-22): read-only unexpected-
   CHECK-constraint audit. db.c declares no CHECK
   constraint on any table, and no other guard looks for
   one: the table/index/unique/fk/notnull/default guards
   each check one declared facet, and the trigger/extra-
   index/view/extra-table guards count unexpected objects,
   so a hand-added CHECK on a canonical table -- a length
   cap on messages.body, a status enum on tasks -- passes
   every facet while legitimate writes start failing as
   scattered constraint errors and doctor calls the
   database healthy. CREATE TABLE IF NOT EXISTS keeps such
   a table forever; nothing in the open path drops the
   constraint. SQLite exposes no pragma listing CHECK
   constraints, so this module scans the stored CREATE
   TABLE text in sqlite_master for a CHECK token outside
   string literals, quoted identifiers and comments: a
   default of 'check' or a quoted "check" column is not a
   constraint and must not taint the verdict. It only
   reports; it never creates, alters, or repairs. Caller
   owns the handle. Scope is the canonical five: a CHECK
   on some other table is that table's own declaration,
   and the extra-table guard already counts the table. */
#ifndef TC_DB_CHECK_GUARD_H
#define TC_DB_CHECK_GUARD_H
#include <sqlite3.h>

/* Return codes for tc_db_check_guard_check. */
#define TC_DB_CHECK_GUARD_OK       0
#define TC_DB_CHECK_GUARD_EINVAL  (-1)  /* NULL argument       */
#define TC_DB_CHECK_GUARD_ESQLITE (-2)  /* schema query failed */

/* Per-table verdicts. Unlike the facet guards there is no
   PRESENT: the expected state is an absence, spelled CLEAN
   so an operator never reads "present" as good news about
   a CHECK constraint db.c never declared. */
#define TC_DB_CHECK_CLEAN   1  /* real table, no CHECK token */
#define TC_DB_CHECK_MISSING 0  /* no object with that name   */
#define TC_DB_CHECK_WRONG  (-1) /* view, or CHECK declared   */

/* Verdict for each table db.c is responsible for creating.
   WRONG covers a same-name view too: a view is not the
   table db.c intends, whatever its SELECT contains.
   Canonical names match case-insensitively, as SQLite
   itself resolves them, so a table created as AGENTS is
   judged on its own declaration, not read as missing. */
typedef struct {
    int agents;
    int rooms;
    int members;
    int tasks;
    int messages;
} tc_db_check_guard;

/* Fill *out with the verdicts. *out is zeroed first, so on
   failure every table reads MISSING rather than stale data.
   A database missing the tables entirely reports all
   MISSING, not an error. Read-only. */
int tc_db_check_guard_check(sqlite3 *db,
                            tc_db_check_guard *out);

/* Count of tables not CLEAN, or -1 when guard is NULL.
   Zero means no canonical table declares a CHECK. */
long tc_db_check_guard_problems(const tc_db_check_guard *guard);

#endif
